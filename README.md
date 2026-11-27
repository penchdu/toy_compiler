# VSC - Very Simple Compiler

After going through Engineering a Compiler 3E, I realized compiler theory isn’t as hard as I thought. I once believed it was nearly impossible to understand, so now I want to build a toy compiler.

Before I start coding I thought it will be very simple, when I am coding I found it is not that simple even it is a toy compiler.

I used AI for auxiliary work: debug, write boring code(read a word from file, dump AST as graph, makefile), and looking up related knowledge.

I named the language **vsl** (very simple language), so the compiler's name is **vsc**.

Project original goal: compile vsl source to x86‑64 or RISC‑V assembly, uses gcc for assembling/linking; run the final executable on CPU.

## Process

### 2026.9.15

The original goal is reached.

Full vsl‑to‑x86‑64 compiler chain except assembler & linker, outputs x86‑64 assembly; gcc assembler & link; the final binary can run on Linux-x86‑64.

Namespace-scope works well. **vsc** does not support function call but **Gemini** wrote a piece of assembly code to call **printf**, I put it in my assembly-dump to print the return value, it works, that is cool! 

I ran a few tests, the vsc-generated and gcc-generated executables produced identical output.

The implement of all module is straightforward and simple, reg-alloc is -O0 style, load/spill every virtual-register use.

Did not implement block, control flow, jump, SSA, optimize, and many other thing.

Plan to go on: SSA, -O1 reg-alloc, maybe a riscv backend, also keep everything simple and self‑designed.


### 2026.9.24

**if/else and block scope are now working.**

VSC can now handle:

- nested `if/else`
- nested `while` `continue` `break`
- nested block scopes
- control-flow basic blocks
- conditional branches and jumps

I tested programs containing deeply nested scopes and multiple `if/else` branches, and multiple `return`, the generated executables produced the expected results.

Next steps: SSA, -O1 register allocation.


### 2026.9.29

**score based inst-selecter & wave reg-alloc (-O1)**

Implemented an innovative wave based reg-alloc method for -O1 optimization:

- **Wave Score Model**: Introduced an asymmetric decay wave model for virtual registers. It simulates usage peaks and rapid post-use decay, dynamically scoring registers for allocation choices.  The idea is that for a virtual register (VR), if it is used continuously or near-continuously in the near future, it generates a smoothly rising peak to signal to the allocator that this VR should not be spilled. If it remains unused beyond a certain range, it rapidly drops into a trough, indicating that this VR can be spilled. The allocator compares the peak values of all VRs at the current position to decide which VR to spill.
- Wave Register Allocator: driven by wave scores (`a1.s`), reducing unnecessary spill compared to the baseline -O0 strategy (`a0.s`). Not spill on every vr use, but spill all vr at the end of every BasicBlock.
- Score-Driven Instruction Scheduler : BasicBlock level, consider critical path latency, functional unit availability (ALU/IMUL/DIV), consumption scores, transient variable, last use, single-line, seems not bad.

Next steps: global-Inst-select and global-reg-alloc



### 2026.10.11

**Random Testing Tool Written by ChatGPT**

GPT wrote a very useful and awesome Python-based random testing tool to stress-test VSC.

It uses random seeds to generate programs with configurable variable counts, nesting depths, and AST statement budgets. It supports deeply nested `if/else` and `while` constructs, and can selectively enable or disable language features through a JSON configuration file. The tool compiles and runs each generated program with both GCC and VSC, then compares their results to automatically detect miscompilation.

I ran it several times, testing 1,000 programs per run, with up to 140 variables, a maximum nesting depth of 30, and an AST statement budget of 320 per program. All tests passed.

Reg-state merge for the back edge of while-body is implemented, without `spill all`. I think it is not an easy task.


**`continue` and `break` register-state handling implemented.**

The allocator saves the register state at each `continue` and `break` point, then reconciles it with the target state after the while-loop allocation is completed. `continue` transfers control back to the while-condition, while `break` transfers control to the loop exit.

The random testing tool now generates `continue` and `break` as well, including statements after them to exercise dead-code handling. I ran multiple rounds of 1,000-program differential tests with both constructs enabled, including a run with `if/else` disabled to specifically test loop control flow without relying on the `spill all` behavior at branch boundaries. All tests passed. 

I use the method designed for while-body to implement `continue` and `break`, it works, honestly, I’m quite surprised, I thought these two token are much more complex than while-body.

Still need to reason more carefully about the correctness of `continue` and `break` register-state reconciliation, even though extensive random testing has not revealed any problems yet.



### 2026.10.12

**if/else branch merge without spill-all is implemented**

Previously, spill-all at the end of `then/else` branches. Now, merge the register state of `then/else` branches at the end of if-scope. 

Just use the same way of `while` to implemente `then/else`, works.
Current merge algorithm is too simple. an improve is: consider future VR use after if-scope, reduce reg-spill.
20k+ random case passed.


### 2026.11.26

- crude SSA form + SSA-based simple optimizations (constant/copy propagation, new `OP_COPY_SSA`)

  Crude copy-based SSA (no phi nodes): each variable keeps a `vector<int> ssa` version chain — assignment pushes a new vr, a read takes the latest. Writing an outer variable creates an inner SSA alias whose `out_base_vr` is the version visible on entry; scope exit and loop back-edges merge versions via `OP_COPY_SSA`.

- entry function takes one `int` parameter: `int test(int x)`
- trimmed clang18
- compare generated asm & run-time speed vs gcc -O2 (`vsc_test/`)
- updated instruction scheduling with magic numbers
- shorten live range after scheduling (fewer spills)
- fold consecutive load-use-victim in RA (cuts ~30% mov)
- dead code elimination


## Project Status
- [x] Lexer
- [x] two-stack Parser
- [ ] Pratt Parser
- [x] AST
- [x] namespace Scope manage
- [x] Control flow Scope manage / BasicBlock
- [x] Symbol table
- [ ] Liveness analysis
- [x] crude SSA
- [x] basic optimize
- [x] SSA-based simple optimize
- [x] basic Semantic analysis
- [x] Three-address IR
- [x] x64 Inst-select
- [x] x64 Inst-schedule (BasicBlock-level, use score)
- [ ] x64 Inst-schedule (global, use score)
- [x] x64 -O0 reg-alloc	(spill/reload)
- [x] x64 -O1 reg-alloc (BasicBlock-level wave)
- [x] x64 -O1 reg-alloc (local register state reconciliation on control-flow edges)
- [ ] x64 -O1 reg-alloc (global wave)
- [x] x64 asm


## Supported Keywords


- `=`  `*`  `/`  `(`  `)`  `{`  `}`  `;`  `<`  `<=`  `>`  `>=`  `==`  `!=`
- `+` (binary add only)
- `-` (binary minus only)
- `int` `return` `if` `else` `while` `continue` `break`


## Language Restrictions
- only one function, with exactly one `int` parameter
- no function calls, no ABI
- type only `int`
- identifiers follow the same naming rules as in the C language



## Compiler components detail


#### Scope Management & Lexical Scoping


Implements a hierarchical lexical scoping mechanism to support nested code blocks (`{ ... }`), control-flow branching (`if`/`else`), and correct variable name resolution.

- Scope Tree Architecture: 

	Each `Scope` maintains a parent pointer and child references, forming a hierarchical scope tree. Variables are declared within the symbol table of their enclosing scope.
	
- Lexical Resolution & Variable Shadowing: 

	Name lookup starts from the innermost active scope and walks outward through parent scopes. An identifier declared in an inner scope shadows an identifier with the same name in an outer scope.
- Control-Flow Scoping & Basic Blocks: 
	
	`if`/`else` constructs create dedicated scopes for conditions, branches, and control-flow join points. These scopes are later used to organize basic blocks, jump targets, and control-flow edges.
	
- Name Disambiguation: 

	During semantic analysis, variables are assigned unique internal names (for example, `global_a` and `block2_a`) so that shadowed identifiers can be distinguished in the flat intermediate representation.


### Scope-based Compiler Architecture

`Scope` is central internal representation throughout the compiler pipeline.

In many traditional compilers, lexical scope, AST structure, control-flow graph, and basic blocks are represented by separate data structures. VSC takes a simpler approach: these structures are unified through a hierarchical `Scope` tree.

A `Scope` represents not only a lexical block, but also a control-flow region.

A Scope can represent:

- normal block scope `{ ... }`
- `if/else` branches
- `while` loops
- loop control targets (`break` / `continue`)
- basic block boundaries

The same Scope tree is used by:

- semantic analysis
- TAC generation
- basic block construction
- instruction scheduling
- register allocation

The compiler pipeline can be viewed as:

```
source code
    |
    v
 Scope tree
    |
    +---- TAC generation
    |
    +---- Basic blocks
    |
    +---- Instruction scheduling
    |
    +---- Register allocation
    |
    v
assembly
```

### Control Flow Through Scope

Control flow is also represented using Scope relationships.

For example, a `while` Scope contains:

```
while Scope
    |
    +-- condition Scope
    |
    +-- body Scope
```

The loop Scope owns the targets of `break` and `continue`.

- `continue` transfers control back to the loop condition.
- `break` transfers control to the code after the loop.

Nested loops naturally work because each loop Scope keeps its own control-flow targets.

```
outer while Scope
    |
    +-- inner while Scope
            |
            +-- continue -> inner condition
            +-- break    -> after inner while
```

### Scope and Reachability

`Scope` also defines reachable code boundaries.

When a terminating statement such as `break`, `continue`, or `return` appears, VSC inserts a `bb_terminate` marker.

The following statements remain in the source Scope tree, but they are unreachable and do not generate TAC.

This is important for register allocation:

- TAC generation does not create instructions for dead code.
- Register allocation does not allocate physical registers for unreachable
  instructions.
- The virtual-register state is therefore not polluted by dead code.

This simple mechanism makes control-flow handling and register-state
tracking much more reliable.



### DAG Construction
...



### Three Address Code

- `bb_terminate` 

	Ab optional optimization method used to eliminate some dead code and dead jump labels. 


### Instruction Select
...

### Instruction Schedule

- The main target is to reduce spill under limited physical registers, not parallelism.

- Schedule priority:

	Score‑Driven Instruction Scheduler: Refined scheduling based on critical‑path latency, functional‑unit availability(ALU/IMUL/DIV), and remaining‑usage hints from scope‑level transient‑variable consumption; no explicit register‑pressure modelling.



### Register Allocation

- `pre_cond_swap_pr` & `after_cond_swap_pr`: 

	A temporary physical register used to break register move cycles during this state transition. It does not preserve program state; it only provides temporary storage for register swapping.


- `mc_victim`

	A debugging marker used to track potential dirty-value loss across control-flow edges. It records physical registers containing virtual registers that become dirty after a loop body, while they were clean before entering the body. When such a register is spilled later, the allocator must generate a store instruction. Otherwise, the updated value may be lost because the new value only exists in the physical register. `mc_victim` helps detect this kind of incorrect spill behavior.


### Optimization Goal

```c

-O0:
- no optimize


-O1:
- constant fold
- dead code eliminate

```


## Basic Test

```c

$make
$./test/basic_test.sh

```

## Random Test

```c

$make
$./test/random_test/random_test.sh 2000

```

output:

```c

Random seed: 1791997507512941761
Cases: 2000
Config: vsc/test/python_random_test/vsl_fuzz_config.json
Random seed: 1791997507512941761
Cases: 2000; variables: 2..100; max depth: 30; budget: 320
Enabled tokens: if, else, while, break, continue
Force statements after break/continue: True
Fully random control-placement probability: 25% per program

...
...

===== Differential test summary =====
total: 2000
generated break statements: 39010
generated continue statements: 38787
direct loop-body break statements: 12006
direct loop-body continue statements: 11858
statements forced after break/continue: 76588
programs using fully random control placement: 495/2000
block-start controls: break=10327, continue=10280
pass: 2000
No differences or compile failures found.

```



## Single Test

```c

$make
$./build/vsc test.c	#generate a0.s a1.s
$gcc a0.s -o a0
$gcc a1.s -o a1
$./a0
$./a1

```


example `test.c`:

```c



int test(int x)
{
	int i = 5;
	int a = 0;
	int b = 1;
	int c = 2;

	while ((i = i - 1) > 0)
	{
		a = a + i;

		if (i == 3)
		{
			b = b + a;
			continue;
			a = 100;
		}
		else
		{
			c = c + i;
		}

		if (i == 2)
		{
			b = b + 10;
			break;
			c = 200;
		}
		else
		{
			a = a + c;
		}

		c = c + 1;
	}

	return a + b + c + i;
}



```


### AST

```

========== ast ==========
======b0=0  parent=0====== SEM_FILE_SCOPE

    ======test=1  parent=0====== SEM_FUNC_DEFINE
    symbol: x %0
    ast:
    └── [del TYPE_INT]
        └── [var x %0]
    ast:
    └── [del TYPE_INT]
        └── [var i]
    ast:
    └── [OP_ASSIGN %-1]
        ├── [var i]
        └── [num 5]
    ast:
    └── [del TYPE_INT]
        └── [var a]
    ast:
    └── [OP_ASSIGN %-1]
        ├── [var a]
        └── [num 0]
    ast:
    └── [del TYPE_INT]
        └── [var b]
    ast:
    └── [OP_ASSIGN %-1]
        ├── [var b]
        └── [num 1]
    ast:
    └── [del TYPE_INT]
        └── [var c]
    ast:
    └── [OP_ASSIGN %-1]
        ├── [var c]
        └── [num 2]

        ======.L_b2_while=2  parent=1====== SEM_WHILE

            ======.L_b3_while2_cond=3  parent=2====== SEM_WHILE_COND out=32  in=30 8 
            ast:
            └── [OP_CMP_LE %-1]
                ├── [OP_ASSIGN %-1]
                │   ├── [var i]
                │   └── [OP_SUB %-1]
                │       ├── [var i]
                │       └── [num 1]
                └── [num 0]

            ======.L_b4_while2_body=4  parent=2====== SEM_WHILE_BODY
            ast:
            └── [OP_ASSIGN %-1]
                ├── [var a]
                └── [OP_ADD %-1]
                    ├── [var a]
                    └── [var i]

                ======.L_b5_if5=5  parent=4====== SEM_IF

                    ======.L_b6_if5_cond=6  parent=5====== SEM_IF_cond out=13
                    ast:
                    └── [OP_CMP_NE %-1]
                        ├── [var i]
                        └── [num 3]

                    ======.L_b7_if5_then=7  parent=5====== SEM_IF_then
                    ast:
                    └── [OP_ASSIGN %-1]
                        ├── [var b]
                        └── [OP_ADD %-1]
                            ├── [var b]
                            └── [var a]

                        ======.L_b8_while2_continue=8  parent=7====== SEM_CONTINUE out=3 virtual

                        ======.L_b9_SEM_bb_terminate=9  parent=7====== SEM_bb_terminate virtual

                        ======.L_b10=10  parent=7====== SEM_UNNAMED_SCOPE virtual

                        ======.L_b11=11  parent=7====== SEM_UNNAMED_SCOPE virtual
                        ast:
                        └── [OP_ASSIGN %-1]
                            ├── [var a]
                            └── [num 100]

                        ======.L_b12_then7_tail=12  parent=7====== SEM_UNNAMED_SCOPE out=15 virtual

                    ======.L_b13_if5_else=13  parent=5====== SEM_IF_else  in=6 
                    ast:
                    └── [OP_ASSIGN %-1]
                        ├── [var c]
                        └── [OP_ADD %-1]
                            ├── [var c]
                            └── [var i]

                        ======.L_b14_else13_tail=14  parent=13====== SEM_UNNAMED_SCOPE out=15 virtual

                    ======.L_b15_if5_tail=15  parent=5====== SEM_UNNAMED_SCOPE  in=12 14  virtual

                ======.L_b16=16  parent=4====== SEM_UNNAMED_SCOPE virtual

                ======.L_b17_if17=17  parent=4====== SEM_IF

                    ======.L_b18_if17_cond=18  parent=17====== SEM_IF_cond out=25
                    ast:
                    └── [OP_CMP_NE %-1]
                        ├── [var i]
                        └── [num 2]

                    ======.L_b19_if17_then=19  parent=17====== SEM_IF_then
                    ast:
                    └── [OP_ASSIGN %-1]
                        ├── [var b]
                        └── [OP_ADD %-1]
                            ├── [var b]
                            └── [num 10]

                        ======.L_b20_while2_break=20  parent=19====== SEM_BREAK out=32 virtual

                        ======.L_b21_SEM_bb_terminate=21  parent=19====== SEM_bb_terminate virtual

                        ======.L_b22=22  parent=19====== SEM_UNNAMED_SCOPE virtual

                        ======.L_b23=23  parent=19====== SEM_UNNAMED_SCOPE virtual
                        ast:
                        └── [OP_ASSIGN %-1]
                            ├── [var c]
                            └── [num 200]

                        ======.L_b24_then19_tail=24  parent=19====== SEM_UNNAMED_SCOPE out=28 virtual

                    ======.L_b25_if17_else=25  parent=17====== SEM_IF_else  in=18 
                    ast:
                    └── [OP_ASSIGN %-1]
                        ├── [var a]
                        └── [OP_ADD %-1]
                            ├── [var a]
                            └── [var c]

                        ======.L_b26_else25_tail=26  parent=25====== SEM_UNNAMED_SCOPE out=28 virtual

                    ======.L_b27=27  parent=17====== SEM_UNNAMED_SCOPE virtual

                    ======.L_b28_if17_tail=28  parent=17====== SEM_UNNAMED_SCOPE  in=24 26  virtual

                ======.L_b29=29  parent=4====== SEM_UNNAMED_SCOPE virtual
                ast:
                └── [OP_ASSIGN %-1]
                    ├── [var c]
                    └── [OP_ADD %-1]
                        ├── [var c]
                        └── [num 1]

                ======.L_b30_while2_body_tail=30  parent=4====== SEM_UNNAMED_SCOPE out=3 virtual

            ======.L_b31=31  parent=2====== SEM_UNNAMED_SCOPE virtual

            ======.L_b32_while2_tail=32  parent=2====== SEM_UNNAMED_SCOPE  in=3 20  virtual

        ======.L_b33=33  parent=1====== SEM_UNNAMED_SCOPE virtual
        ast:
        └── [OP_SAVE_RET_VALUE %-1]
            └── [OP_ADD %-1]
                ├── [OP_ADD %-1]
                │   ├── [OP_ADD %-1]
                │   │   ├── [var a]
                │   │   └── [var b]
                │   └── [var c]
                └── [var i]

        ======.L_b34=34  parent=1====== SEM_UNNAMED_SCOPE virtual

=========================



```




the `vsc` compile the .cpp into two assembly: `a0.s` and `a1.s`


###  -O0  a0.s  

---

```c

spill every register use
...

```

###  -O1  a1.s  

---




```


.intel_syntax noprefix
.globl test 

test:
	push rbp 
	mov rbp, rsp 
	sub rsp, 80 

	push rbx 
	sub rsp, 8 
	                                       #ra eax i=%2
	mov eax, 5                             #assign, i=%2 5=%1, cyc 0
	                                       #ra ecx a=%4
	mov ecx, 0                             #assign, a=%4 0=%3, cyc 1
	                                       #ra edx b=%6
	mov edx, 1                             #assign, b=%6 1=%5, cyc 2
	                                       #ra ebx c=%8
	mov ebx, 2                             #assign, c=%8 2=%7, cyc 3

.L_b3_while2_cond:
	                                       #ra esi i=%12
	mov esi, eax                           #sub, i=%12 i=%2 1=%10, cyc 0
	sub esi, 1                             #sub, i=%12 i=%2 1=%10, cyc 0
	cmp esi, 0                             #cmple, %13=%13 i=%12 0=%9, cyc 2
	                                       #victim  check_dead_vr, esi i=%12
	mov eax, esi                           #cp_ssa, i=%2 i=%12, cyc 3
	jle .L_b32_while2_tail 

.L_b4_while2_body:
	                                       #ra esi a=%15
	mov esi, ecx                           #add, a=%15 a=%4 i=%2, cyc 0
	add esi, eax                           #add, a=%15 a=%4 i=%2, cyc 0

.L_b6_if5_cond:
	cmp eax, 3                             #cmpne, %17=%17 i=%2 3=%16, cyc 0
	jne .L_b13_if5_else 

.L_b7_if5_then:
	                                       #ra r8d b=%19
	mov r8d, edx                           #add, b=%19 b=%6 a=%15, cyc 0
	add r8d, esi                           #add, b=%19 b=%6 a=%15, cyc 0

.L_b8_while2_continue:
	                                       #victim  check_dead_vr, r8d b=%19
	mov edx, r8d                           #cp_ssa, b=%6 b=%19, cyc 0
	mov ecx, esi                           #cp_ssa, a=%4 a=%15, cyc 1
	                                       #victim  while recover, esi a=%15
	jmp .L_b3_while2_cond 

.L_b11:
	jmp .L_b15_if5_tail 

.L_b13_if5_else:
	                                       #ra r8d c=%23
	mov r8d, ebx                           #add, c=%23 c=%8 i=%2, cyc 0
	add r8d, eax                           #add, c=%23 c=%8 i=%2, cyc 0

.L_b14_else13_tail:
	                                       #victim  check_dead_vr, r8d c=%23
	mov ebx, r8d                           #cp_ssa, c=%8 c=%23, cyc 0
	jmp .L_b15_if5_tail 

.L_b15_if5_tail:

.L_b18_if17_cond:
	cmp eax, 2                             #cmpne, %25=%25 i=%2 2=%24, cyc 0
	jne .L_b25_if17_else 

.L_b19_if17_then:
	                                       #ra r8d b=%28
	mov r8d, edx                           #add, b=%28 b=%6 10=%26, cyc 0
	add r8d, 10                            #add, b=%28 b=%6 10=%26, cyc 0

.L_b20_while2_break:
	                                       #victim  check_dead_vr, r8d b=%28
	mov edx, r8d                           #cp_ssa, b=%6 b=%28, cyc 0
	mov ecx, esi                           #cp_ssa, a=%4 a=%15, cyc 1
	                                       #victim  while recover, esi a=%15
	jmp .L_b32_while2_tail 

.L_b23:
	jmp .L_b28_if17_tail 

.L_b25_if17_else:
	                                       #ra r8d a=%32
	mov r8d, esi                           #add, a=%32 a=%15 c=%8, cyc 0
	add r8d, ebx                           #add, a=%32 a=%15 c=%8, cyc 0

.L_b26_else25_tail:
	                                       #victim  check_dead_vr, r8d a=%32
	mov esi, r8d                           #cp_ssa, a=%15 a=%32, cyc 0
	jmp .L_b28_if17_tail 

.L_b28_if17_tail:

.L_b29:
	                                       #ra r8d c=%35
	mov r8d, ebx                           #add, c=%35 c=%8 1=%33, cyc 0
	add r8d, 1                             #add, c=%35 c=%8 1=%33, cyc 0

.L_b30_while2_body_tail:
	                                       #victim  check_dead_vr, esi a=%15
	mov ecx, esi                           #cp_ssa, a=%4 a=%15, cyc 0
	                                       #victim  check_dead_vr, r8d c=%35
	mov ebx, r8d                           #cp_ssa, c=%8 c=%35, cyc 1
	jmp .L_b3_while2_cond 

.L_b32_while2_tail:

.L_b33:
	                                       #victim  check_dead_vr, ecx a=%4
	                                       #victim  check_dead_vr, edx b=%6
	                                       #ra ecx %36=%36
	add ecx, edx                           #add, %36=%36 a=%4 b=%6, cyc 0
	                                       #victim  check_dead_vr, ecx %36=%36
	                                       #victim  check_dead_vr, ebx c=%8
	                                       #ra ecx %37=%37
	add ecx, ebx                           #add, %37=%37 %36=%36 c=%8, cyc 2
	                                       #victim  check_dead_vr, ecx %37=%37
	                                       #victim  check_dead_vr, eax i=%2
	                                       #ra ecx %38=%38
	add ecx, eax                           #add, %38=%38 %37=%37 i=%2, cyc 4
	                                       #victim  check_dead_vr, ecx %38=%38
	mov eax, ecx 


.L_return:
	add rsp, 8 
	pop rbx 
	mov rsp, rbp 
	pop rbp 
	ret 

.section .note.GNU-stack,"",@progbits




```


## compare with clang(trimmed) and gcc

I used AI to develop a few scripts to generate test-cases and to compare vsc against gcc/clang. The scripts are in vsc_test\time_compare.
I chose clang-20.1.8 as the base and used AI to trim its algebraic expression simplification; the diff of the trimmed clang is in `vsc_test\clang_change\clang_diff`.
gcc was not trimmed at all.
I use magic numbers in instruction scheduling for single-BB arithmetic cases, plus some simple optimizations, so vsc often looks better than clang -O2 and gcc -O2 on these simple cases.

using the scripts in vsc_test/time_compare to do the compare, an example result of `time_compare_outer_loop.sh` is:

- case: test case name
- loops: out-loop times
- vs c18: runtime ratio of vsc-compiled vs clang18-compiled executables
- gcc_O0: exec time of gcc 13.3.0 with -O0
- gcc_O2: exec time of gcc 13.3.0 with -O2
- clang_O2: exec time of clang 20.1.2 with -O2
- clang18: exec time of trimmed clang-20.1.8 with -O2
- vsc: exec time of vsc 01
- *-asm: all-inst/spill/reload

```c
| case            | loops  | vs c18  | gcc_O0 | gcc_O2 | clang_O2 | clang18 | vsc | clang18-asm | vsc-asm | 
| --------------- | ------ | ------- | ------ | ------ | -------- | ------- | --- | ----------- | ------- | 
| 9var_rand       | 5.4M   | 95.9%   | 191    | 78     | 59       | 100     | 96  | 137/0/0     | 144/0/0 |   WIN
| 10var_rand      | 4.3M   | 97.9%   | 150    | 62     | 58       | 71      | 70  | 158/0/0     | 159/0/0 |   WIN
| 11var_rand      | 3.6M   | 97.9%   | 148    | 72     | 64       | 81      | 80  | 206/0/0     | 207/0/0 |   WIN
| 12var_rand      | 3.0M   | 95.7%   | 124    | 59     | 41       | 76      | 73  | 241/0/0     | 239/0/0 |   WIN
| 13var_rand      | 2.5M   | 96.0%   | 147    | 91     | 59       | 98      | 94  | 327/1/1     | 326/4/4 |   WIN
| 14var_rand      | 2.1M   | 98.1%   | 142    | 77     | 57       | 91      | 89  | 409/3/7     | 407/11/11 |   TIE
| 15var_rand      | 1.9M   | 100.2%  | 133    | 86     | 53       | 88      | 89  | 429/5/15    | 415/10/11 |   TIE
| 16var_rand      | 1.6M   | 93.5%   | 115    | 72     | 54       | 82      | 77  | 512/14/29   | 484/16/18 |   WIN
| 17var_rand      | 1.4M   | 99.6%   | 135    | 79     | 60       | 82      | 81  | 641/22/58   | 597/24/34 |   TIE
| 18var_rand      | 1.3M   | 96.8%   | 108    | 61     | 54       | 67      | 64  | 691/28/72   | 634/33/45 |   WIN
| 19var_rand      | 1.1M   | 99.2%   | 117    | 74     | 52       | 77      | 76  | 790/29/83   | 734/37/58 |   TIE
| 20var_rand      | 1.0M   | 92.4%   | 116    | 68     | 50       | 73      | 67  | 788/36/95   | 734/40/63 |   WIN
| 21var_rand      | 930.9k | 95.4%   | 117    | 78     | 59       | 84      | 80  | 1086/49/153 | 976/57/107 |   WIN
| 22var_rand      | 846.3k | 94.1%   | 111    | 83     | 62       | 84      | 80  | 1186/55/183 | 1099/61/139 |   WIN
| 23var_rand      | 772.7k | 88.8%   | 101    | 68     | 52       | 78      | 69  | 1253/58/196 | 1147/66/158 |   WIN
| 24var_rand      | 708.3k | 100.7%  | 112    | 84     | 59       | 86      | 86  | 1461/60/241 | 1332/70/197 |   TIE
| 25var_rand      | 651.6k | 91.3%   | 102    | 69     | 58       | 75      | 68  | 1460/72/242 | 1344/89/203 |   WIN
| 26var_rand      | 601.5k | 93.5%   | 91     | 67     | 52       | 70      | 65  | 1486/78/239 | 1346/89/212 |   WIN
| 27var_rand      | 557.0k | 86.6%   | 108    | 75     | 62       | 82      | 71  | 1856/70/335 | 1704/98/279 |   WIN
| 28var_rand      | 517.2k | 89.3%   | 100    | 74     | 64       | 80      | 71  | 1933/83/387 | 1774/103/320 |   WIN
| 29var_rand      | 481.5k | 89.3%   | 97     | 72     | 67       | 77      | 69  | 2038/101/428 | 1833/106/342 |   WIN
| 30var_rand      | 449.4k | 95.1%   | 103    | 73     | 62       | 79      | 75  | 2270/105/499 | 2039/111/412 |   WIN
| 31var_rand      | 420.4k | 90.6%   | 90     | 69     | 53       | 69      | 63  | 2082/101/450 | 1921/114/368 |   WIN
| 32var_rand      | 394.1k | 90.7%   | 99     | 72     | 62       | 76      | 69  | 2493/102/527 | 2284/131/441 |   WIN
| 33var_rand      | 370.3k | 92.1%   | 110    | 92     | 69       | 89      | 82  | 3025/110/657 | 2766/130/576 |   WIN
| 34var_rand      | 348.5k | 94.9%   | 108    | 86     | 63       | 85      | 81  | 3056/118/698 | 2802/135/605 |   WIN
| 35var_rand      | 328.6k | 92.0%   | 112    | 90     | 68       | 91      | 84  | 3519/136/827 | 3243/158/721 |   WIN
| 36var_rand      | 310.3k | 92.9%   | 99     | 84     | 66       | 82      | 77  | 3467/138/820 | 3178/148/712 |   WIN
| 37var_rand      | 293.5k | 89.2%   | 106    | 83     | 66       | 86      | 77  | 3685/144/882 | 3344/153/771 |   WIN
| 38var_rand      | 278.1k | 90.5%   | 103    | 88     | 67       | 85      | 77  | 3875/141/972 | 3583/176/862 |   WIN
| 39var_rand      | 263.8k | 90.4%   | 94     | 79     | 60       | 82      | 74  | 3906/137/929 | 3608/168/844 |   WIN
| 40var_rand      | 250.6k | 91.7%   | 92     | 72     | 55       | 72      | 66  | 3784/160/943 | 3472/180/837 |   WIN
| 41var_rand      | 238.4k | 89.0%   | 98     | 80     | 63       | 83      | 74  | 4494/176/1139 | 4163/207/1068 |   WIN
| 42var_rand      | 227.1k | 86.6%   | 92     | 77     | 60       | 79      | 69  | 4313/179/1112 | 3980/194/1005 |   WIN
| 43var_rand      | 216.5k | 92.3%   | 105    | 88     | 70       | 87      | 80  | 5248/176/1373 | 4817/205/1259 |   WIN
| 44var_rand      | 206.7k | 92.0%   | 102    | 89     | 65       | 85      | 78  | 5302/183/1392 | 4909/220/1283 |   WIN
| 45var_rand      | 197.5k | 89.3%   | 90     | 81     | 64       | 78      | 70  | 5101/199/1381 | 4755/210/1271 |   WIN
| 46var_rand      | 188.9k | 91.8%   | 100    | 86     | 67       | 84      | 77  | 5755/182/1555 | 5320/219/1422 |   WIN
| 47var_rand      | 180.8k | 88.6%   | 102    | 81     | 66       | 81      | 71  | 5775/180/1562 | 5299/207/1420 |   WIN
| 48var_rand      | 173.3k | 89.3%   | 94     | 79     | 64       | 80      | 71  | 5914/233/1618 | 5431/229/1499 |   WIN
| 49var_rand      | 166.2k | 90.3%   | 105    | 93     | 71       | 95      | 86  | 7088/224/1995 | 6500/245/1826 |   WIN
| 50var_rand      | 159.6k | 93.0%   | 114    | 90     | 64       | 90      | 84  | 6849/210/1941 | 6319/237/1743 |   WIN
| 51var_rand      | 153.3k | 89.9%   | 98     | 84     | 67       | 87      | 78  | 7199/256/2107 | 6766/270/1956 |   WIN
| 52var_rand      | 147.4k | 87.0%   | 99     | 86     | 65       | 89      | 77  | 7245/232/2061 | 6725/269/1923 |   WIN
| 53var_rand      | 141.9k | 91.3%   | 94     | 82     | 63       | 85      | 77  | 7311/265/2158 | 6838/285/2003 |   WIN
| 54var_rand      | 136.6k | 95.1%   | 104    | 94     | 73       | 89      | 85  | 8508/253/2504 | 7928/290/2352 |   WIN
| 55var_rand      | 131.6k | 89.0%   | 114    | 97     | 71       | 91      | 81  | 8387/266/2472 | 7843/277/2358 |   WIN
| 56var_rand      | 126.9k | 91.3%   | 89     | 79     | 62       | 75      | 69  | 7700/244/2264 | 7134/270/2105 |   WIN
| 57var_rand      | 122.5k | 85.7%   | 99     | 118    | 66       | 88      | 75  | 8471/265/2478 | 7887/302/2343 |   WIN
| 58var_rand      | 118.3k | 91.5%   | 101    | 90     | 67       | 87      | 79  | 9191/257/2749 | 8628/314/2608 |   WIN
| 59var_rand      | 114.3k | 92.9%   | 96     | 87     | 65       | 84      | 78  | 9234/285/2763 | 8695/343/2674 |   WIN
| 60var_rand      | 110.4k | 94.4%   | 90     | 83     | 63       | 80      | 75  | 9174/286/2736 | 8561/342/2601 |   WIN
| 61var_rand      | 106.8k | 94.8%   | 97     | 87     | 68       | 80      | 76  | 9816/277/2998 | 9196/323/2869 |   WIN
| 62var_rand      | 103.4k | 91.8%   | 100    | 87     | 67       | 83      | 77  | 10221/290/3150 | 9606/350/3008 |   WIN
| 63var_rand      | 100.1k | 88.8%   | 95     | 91     | 68       | 89      | 79  | 10332/326/3204 | 9683/339/3043 |   WIN

================================================================
  Done: 11/26/2026 16:08:53
------------------------------------------------
  Summary (vsc_O1 vs clang18):
    WIN  = 50
    TIE  = 5
    LOSE = 0
    Total= 55
------------------------------------------------
  Summary (vsc_O1 vs gcc_O2):
    WIN  = 40
    LOSE = 15
================================================================
```