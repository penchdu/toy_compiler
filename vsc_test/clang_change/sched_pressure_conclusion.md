# 寄存器压力感知调度验证总结

> 日期：2026-11-15
> 目标：验证「在相同 6 物理寄存器限制下，vsc 相对 gcc6/clang18 的优势来源是调度阶段主动感知寄存器压力、优先释放寄存器，而非 vsc 可用寄存器更多」这一核心假设。

---

## 1. 核心假设

在 6 物理寄存器限制（`X64PR_MAX = 6`）下，vsc 相对 gcc6/clang18 的 0 spill 优势，来自**调度阶段主动感知寄存器压力、从源头压缩活跃寄存器数**，而不是 vsc 拥有更多可用寄存器。

验证思路：给 gcc6 加 `-fsched-pressure`、给 clang18 加 `-mllvm -misched-regpressure`，让两者的调度器也做压力感知，对比「带压力感知」与「不带压力感知」两套汇编，看 spill 是否有改善。

---

## 2. 测试环境

| 组件 | 版本 | 说明 |
|------|------|------|
| 操作系统 | WSL Ubuntu 24.04.3 (noble) | |
| gcc6 | 13.3.0 / 16.0.1 (trunk) | 用 `-ffixed-*` 预留 9 个寄存器模拟 6 寄存器 |
| 系统 clang | 20.1.2 | 16 寄存器（用于验证压力感知的真实效果） |
| 裁剪 clang18 | clang-20.1.8（自编译） | 内置 6 物理寄存器限制，禁止代数化简/CSE |
| vsc | 自编译 | `X64PR_MAX = 6` |
| 关键测试用例 | 7 个 | 19var1 / 19var1_1 / 19var2 / 19var4 / 10var / 7_a / 38_a2 |

---

## 3. 验证方法

1. 修改 [gen_all_asm.sh](../../time_compare/gen_all_asm.sh)，新增环境变量开关 `SCHED_PRESSURE`（默认 `1` 启用压力参数，`0` 生成 baseline）。
2. 生成 press/base 两套汇编，逐 case 统计 spill / ld（reload）。
3. clang 侧通过 `-mllvm -misched-regpressure[=true|false]` 和 `-mllvm -enable-misched` 控制压力跟踪与 Pre-RA 调度；裁剪 clang18 额外受 `six_pr_PreRAScheduler` 环境变量控制。

---

## 4. gcc 侧：`-fsched-pressure` 是「被动止损」

### 4.1 x86 后端默认关闭 sched1

用 `gcc -Q -O3 --help=optimizers` 实测：

```
-fschedule-insns    [disabled]   ← sched1（寄存器分配前的调度）默认关闭
-fschedule-insns2   [enabled]    ← sched2（寄存器分配后的调度）默认开启
```

`-fsched-pressure` 只在 sched1 阶段生效。x86 后端在 -O2/-O3 下默认不启用 `-fschedule-insns`（sched1），所以裸加 `-fsched-pressure` 时 sched1 根本没运行，参数自然无效。

> 注意：网上流传的「-O2 及以上默认开启 -fschedule-insns」对 x86 不成立。

### 4.2 归因测试：`-fsched-pressure` 是「止损」而非「增益」

显式开启 sched1 后，对 38var2 做归因对比（gcc 16）：

| 配置 | spill | insn | 解读 |
|------|-------|------|------|
| A. `-O3` baseline（无 sched1） | 1466 | 2084 | x86 默认状态 |
| B. `-O3 -fschedule-insns`（只开 sched1） | **1685** | 2318 | spill 暴增 +219 |
| C. B + `-fsched-pressure` | **1544** | 2180 | 挽回 141，仍比 A 差 78 |
| D~G. cycle-accurate-model / sched-pressure-algorithm 变体 | 1544~1673 | — | 无进一步改善 |

结论：sched1 本身（追 ILP 不顾压力）会把 spill 搞坏（1466 → 1685），`-fsched-pressure` 只是「部分止损」（→ 1544），最终仍比不调度差。

---

## 5. clang 侧：`-misched-regpressure` 机制与反转效应

### 5.1 压力感知默认开启（源码级验证）

clang 的两个调度开关默认值在 LLVM 源码里都写死为 `true`：

| 开关 | 源码位置 | 默认值 |
|------|---------|--------|
| `EnableRegPressure`（`-misched-regpressure`） | `MachineScheduler.cpp:155` | `cl::init(true)` |
| `EnableMachineSched`（`-enable-misched`） | `MachineScheduler.cpp:339` | `cl::init(true)` |

但整个 Pre-RA 调度 pass 只在 `-O1` 及以上才插入：

- `getOptimizeRegAlloc()` 默认 `return getOptLevel() != CodeGenOptLevel::None`（`TargetPassConfig.cpp:1358`）
- `-O0` → `addFastRegAlloc()`（无调度，压力感知不适用）
- `-O1/-O2/-O3` → `addOptimizedRegAlloc()`（含 MachineScheduler + 压力跟踪）

| 优化级别 | Pre-RA 调度 | 压力跟踪 |
|---------|------------|---------|
| `-O0` | **无**（走快速寄存器分配） | 不适用 |
| `-O1` | 有 | **默认开** |
| `-O2` | 有 | **默认开** |
| `-O3` | 有 | **默认开** |

裁剪 clang18 额外多一层：`addPass(&MachineSchedulerID)` 被 `six_pr_PassEnabled("PreRAScheduler")` 包裹（`TargetPassConfig.cpp:1510`），因此裁剪版还受 `clang18_env.sh` 的 `six_pr_PreRAScheduler` 环境变量控制（系统 clang 无此层）。

> **修正之前的误读**：早期测试「显式加 `-misched-regpressure` 与默认汇编完全一致」曾被解读为「参数无效」。正确解读是——**该选项默认就是 `true`，显式加 `=true` 是 no-op**。真正有效的对比是 `-misched-regpressure=false` 关闭压力跟踪。

### 5.2 压力上限的动态修正链路：misched 其实「知道」只剩 6 个寄存器

针对「clang 调度器是否写死 15 个物理寄存器」「clang18 修改是否没传进分配器」两个质疑，逐层核查了 misched 初始化压力上限的完整链路，结论：**misched 的压力上限是动态计算的，会跟随 reserved 走，既没写死，也无下溢**。

X86 后端存在两套压力上限接口，必须先区分：

| 接口 | 位置 | 口径 | GR64 值 | 读 reserved？ | 谁在用 |
|------|------|------|---------|--------------|--------|
| `getRegPressureLimit` | `X86RegisterInfo.cpp:268` | 寄存器个数 | 12 | ❌ 手写硬编码 | SelectionDAG 老调度器（默认不启用） |
| `getRegPressureSetLimit` | `X86GenRegisterInfo.inc` 末项 | regunit | 32 | ❌ 静态表 | misched（配合动态修正） |

misched 实际走的是 `RegisterClassInfo::computePSetLimit`（`RegisterClassInfo.cpp:203`），在静态压力集上限基础上按 reserved 比例线性修正：

```cpp
unsigned NAllocatableRegs = getNumAllocatableRegs(RC);                    // clang18 后 = 6
unsigned RegPressureSetLimit = TRI->getRegPressureSetLimit(*MF, Idx);     // = 32
unsigned NReserved = RC->getNumRegs() - NAllocatableRegs;                 // = 15 - 6 = 9
return RegPressureSetLimit - TRI->getRegClassWeight(RC).RegWeight * NReserved; // = 32 - 2×9 = 14
```

三个关键常数（clang18 场景）：

- GR64 寄存器类成员数 = **15**（`RAX, RCX, RDX, RBX, RSI, RDI, R8~R14, RSP, RIP`；RBP/R15 本就不在 GR64 内，故成员数是 15 而非 16）
- GR64 压力集静态上限 = **32**（regunit 口径，`PressureLimitTable` 末项 `// 30: GR64`）
- GR64 `RegWeight` = **2**（每个 64 位寄存器占 2 个 32 位 regunit）

修正过程：clang18 预留了 RAX/RBX/R10~R14 共 7 个（另 RSP/RIP 本就 reserved），`NReserved = 15 - 6 = 9`，最终压力上限 `32 - 2×9 = 14` regunit ≈ 7 个 64 位寄存器。

> 此前一度推测「`15 - 2×10 = -5` 无符号下溢导致调度器拿到极大上限」，是记错 GR64 成员数（误为 16）和压力集上限（误为 15）所致，**不成立**：真实公式 `32 - 2×9 = 14` 为正数，无下溢。

**结论**：misched 拿到的压力上限是 14，而非写死的 15/32。它「知道」只剩约 6~7 个寄存器可用。因此 clang18 的 spill 偏多**不是**「调度器误以为有 15 个寄存器」，而是 5.3 节揭示的**策略局部性**问题；reserved 也确已传递进 misched 与 RA 阶段。

### 5.3 压力感知反转效应（16 reg vs 6 reg）

| 环境 | 复杂运算（19var2/19var4） | 规律依赖（19var1/38_a2） |
|------|--------------------------|--------------------------|
| 系统 clang（16 reg） | 压力感知有效，spill 减 5~11 | 完全无效 |
| 裁剪 clang18（6 reg） | **反转**：关压力跟踪 spill 反减 9 | 完全无效 |

核心洞察：clang 的压力感知是**局部贪心止损**，有效性取决于寄存器充裕度。16 reg 下能止损，6 reg 极端稀缺下反而帮倒忙；规律依赖 case 则无论寄存器多少都无效。

### 5.4 三方对照完整数据（6 reg，格式：spill / ld）

| case | 依赖类型 | vsc | gcc6 O1 | gcc6 O2 | gcc6 O3 | clang18 O1 | clang18 O2 | clang18 O3 |
|------|----------|-----|---------|---------|---------|-----------|-----------|-----------|
| 19var1 | 斜对角纯加 | **0/0** | 13/13 | 0/0 | 0/0 | 24/24 | 24/24 | 24/24 |
| 19var1_1 | 树形依赖 | **7/7** | 9/16 | 8/12 | 8/12 | 12/14 | 12/14 | 12/14 |
| 19var2 | 密集混合乘 | 50/**203** | 51/253 | 52/107 | 52/107 | **40**/235 | 49/221 | 49/221 |
| 19var4 | 含除法 | 53/206 | **37**/220 | 37/**103** | 37/103 | 43/238 | 46/231 | 46/231 |
| 10var | 小规模混合 | **0/0** | 1/1 | 0/0 | 0/0 | 7/7 | 2/2 | 2/2 |
| 7_a | 小 while | 8/6 | **0/0** | 0/0 | 0/0 | 3/3 | 14/14 | 14/14 |
| 38_a2 | 大 while | 106/102 | 99/102 | 98/**69** | 98/69 | 104/106 | 104/105 | 104/105 |

> 统计口径：vsc 用 `#memory spill` / `#memory ld` 注释；clang18 用 `Spill` / `Reload` 注释；gcc6 无此类注释，用 `mov [rsp...]` 栈访问近似（store=逗号前 `[rsp`，load=逗号后 `[rsp`）。

三方对比结论：

1. **vsc 的 0 spill 优势集中在「规律依赖 + 纯加减」**：19var1 的 0/0（vs clang18 恒 24/24、gcc6-O1 13/13）、19var1_1 的 7/7、10var 的 0/0 均为最优。
2. **但 vsc 在「除法 / 循环」场景不占优甚至更差**：19var4 上 gcc6 双低（37/103），7_a 上 gcc6 0/0 而 vsc 8/6。
3. **gcc6 的 `-O2` 能「抹平」压力，裁剪 clang18 不能**：gcc6 完整优化管线（reassociate 等）使 19var1 从 O1 的 13 spill 掉到 O2 的 0，ld 也大幅下降（19var2 253→107）；裁剪 clang18 因禁用这些 pass，spill/ld 在 O1/O2/O3 几乎不变。
4. **reload 普遍是 spill 的 2~6 倍**，ld 才是真实内存流量：19var2 上 clang18 40 spill 却 235 reload（近 6 倍）。

---

## 6. 裁剪 pass 补遗：AggressiveInstCombine

### 6.1 作用

LLVM 中端「激进表达式 pattern 组合器」，与普通 `InstCombine` 的区别在于**能识别跨越多条指令的组合 pattern 一次性折叠**：

| Pattern | 例子 |
|---------|------|
| popcount 惯用语 | `x&(x-1)` 循环累加 → `popcnt` |
| 饱和算术 | `icmp + select` → `smax/smin/umax/umin` |
| guarded rotate | 条件移位 → `funnel shift`（`fshl`/`fshr`） |
| 截断链 / 位运算组合 | 多层 `trunc`、any/all-bits-set 检测 |

在 [clang_change.txt](clang_change.txt) 中被归入「2.1 核心代数折叠」，与 `InstCombine`/`InstSimplify`/`Reassociate` 同类——即裁剪体系要禁止的那一类。

### 6.2 LLVM 原始默认与裁剪取值

- LLVM 原始管线：`-O1` 不运行，`-O2`/`-O3` 默认运行（`Level.getSpeedupLevel() > 1` 条件 + `EnableAggressiveInstCombine` 默认 `true`）。这解释了此前裁剪 clang18 只在 `-O2/-O3` 报 `unset` 错误、`-O1` 不报的现象。
- 裁剪取值：`clang18_env.sh` 中 `six_pr_AggressiveInstCombine=${always_disable}`（**默认关闭 = 0**），与 `InstCombine`/`InstSimplify`/`Reassociate` 等同类代数化简 pass 保持一致。

---

## 7. 最终结论

核心假设**成立**，且三方机制得到精确区分：

1. **gcc = 「被动止损」**：`-fsched-pressure` 只在 sched1 里起软约束作用，只能从 sched1 造成的破坏中挽回一部分（1685 → 1544），永远无法优于「不调度」的 1466，更无法 0 spill。

2. **clang = 「局部贪心止损」**：`-misched-regpressure` 默认开启（源码 `cl::init(true)`，`-O1` 及以上生效），但它是局部贪心策略，有效性取决于寄存器充裕度——16 reg 下在复杂运算 case 能止损（spill 减 5~11），6 reg 极端稀缺下反而反转（关压力跟踪 spill 反减 9），规律依赖 case 完全无效。注意：其压力上限本身是动态正确的（`computePSetLimit` 在 clang18 后把 GR64 压力集从 32 修正到 14，见 5.2 节），问题不在「调度器不知道只剩 6 个寄存器」，而在 `tryPressure` 只做单步局部比较、无法像 vsc 那样从全局主动控压。

3. **vsc = 「主动控压」**：`mc_select2` 把「last-use 优先释放 + 生产者-消费者就近配对」作为首要目标，从根本上压缩活跃寄存器数。这使它在「规律依赖 + 纯加减」case 上碾压（19var1 0 spill vs clang18 24 vs gcc6 13），但该优势高度依赖依赖结构的规律性——遇到除法（隐式 RAX/RDX 硬约束）或复杂交错依赖时退化，反而不如 gcc6 的完整优化管线。

**一句话总结**：

- gcc = 「追 ILP 时顺便少溢出一点」（被动止损）
- clang = 「压力默认盯着，但只在寄存器够用时才止损」（局部贪心）
- vsc = 「为了不溢出而重排指令」（主动控压）

三者的控压能力都是**场景相关**的，没有谁全面占优；但 vsc 是三者中唯一把「控压」作为调度首要目标的结构性方案。

---

## 8. 相关文件

| 文件 | 作用 |
|------|------|
| `time_compare/gen_all_asm.sh` | 汇编生成入口，含 `SCHED_PRESSURE` 开关 |
| `time_compare/clang18_env.sh` | 裁剪 clang18 的 pass 开关（含 `six_pr_AggressiveInstCombine`） |
| `time_compare/count_asm.py` | 统一 spill/ld/指令统计 |
| `clang_change.txt` | clang18 裁剪体系总览 |
| `clang18_changes.txt` | 裁剪 pass 完整修改记录 |
| `_clang_sys_matrix.sh` | 系统 clang 多 case/多优化级别压力感知矩阵 |
| `_clang18_matrix.sh` | 裁剪 clang18 压力感知矩阵 |
| `_three_way_compare.sh` | vsc/gcc6/clang18 三方 spill/ld 对照 |
| `_gcc16_sched2_test.sh` 等 `_gcc*` 脚本 | gcc sched1/-fsched-pressure 归因测试 |