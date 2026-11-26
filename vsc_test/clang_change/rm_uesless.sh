#!/bin/bash

# 精简 LLVM 源码：只留 clang（C 编译器）+ X86 target
# 用法: cd ~/workspace/llvm20.1.8 && bash /path/to/rm_uesless.sh

LLVM_ROOT="$(cd "$(dirname "$0")" && pwd)"
echo "=== 精简 LLVM @ $LLVM_ROOT ==="

# =============================================
# 1. 删除不需要的子项目
# =============================================
DIRS_TO_RM=(
    lld
    lldb
    polly
    flang
    mlir
    bolt
    openmp
    libcxx
    libcxxabi
    libunwind
    compiler-rt
    cross-project-tests
)

for d in "${DIRS_TO_RM[@]}"; do
    if [[ -d "$LLVM_ROOT/$d" ]]; then
        rm -rf "$LLVM_ROOT/$d"
        echo "  删除子项目: $d"
    fi
done

# =============================================
# 2. 删除 test/docs/benchmarks/examples/unittests
# =============================================
SUBDIRS_TO_RM=(
    llvm/test
    llvm/docs
    llvm/benchmarks
    llvm/examples
    llvm/unittests
    clang/test
    clang/docs
    clang/unittests
)

for d in "${SUBDIRS_TO_RM[@]}"; do
    if [[ -d "$LLVM_ROOT/$d" ]]; then
        rm -rf "$LLVM_ROOT/$d"
        echo "  删除: $d"
    fi
done

# =============================================
# 3. 只保留 X86 后端 + AArch64/ARM/RISCV (TargetParser tablegen 需要)
# =============================================
TARGET_DIR="$LLVM_ROOT/llvm/lib/Target"
KEEP_TARGETS=("X86" "AArch64" "ARM" "RISCV")
if [[ -d "$TARGET_DIR" ]]; then
    for d in "$TARGET_DIR"/*/; do
        name=$(basename "$d")
        if [[ ! " ${KEEP_TARGETS[*]} " =~ " ${name} " ]]; then
            rm -rf "$d"
            echo "  删除 target: $name"
        fi
    done
    # 删除 target CMakeLists.txt 中非 X86 的引用
    TARGET_CMAKE="$TARGET_DIR/CMakeLists.txt"
    if [[ -f "$TARGET_CMAKE" ]]; then
        # 备份
        cp "$TARGET_CMAKE" "$TARGET_CMAKE.bak"
        # 把 add_llvm_component_group(... ) 全部替换为只剩 X86
        sed -i '/add_llvm_component_group/d' "$TARGET_CMAKE"
        echo 'add_llvm_component_group(X86)' >> "$TARGET_CMAKE"
        echo "  修正 $TARGET_CMAKE"
    fi
fi

# =============================================
# 4. 删除 clang-tools-extra（如果有）
# =============================================
if [[ -d "$LLVM_ROOT/clang-tools-extra" ]]; then
    rm -rf "$LLVM_ROOT/clang-tools-extra"
    echo "  删除: clang-tools-extra"
fi

# =============================================
# 5. 删除其他不需要的顶层目录
# =============================================
EXTRA_DIRS=(
    libc
    libclc
    offload
    pstl
    runtimes
    third-party
    llvm-libgcc
)

for d in "${EXTRA_DIRS[@]}"; do
    if [[ -d "$LLVM_ROOT/$d" ]]; then
        rm -rf "$LLVM_ROOT/$d"
        echo "  删除: $d"
    fi
done

# 删除源码压缩包
find "$LLVM_ROOT" -maxdepth 1 -name '*.tar.*' -delete

# =============================================
# 6. 删除顶层杂项：git/CI/文档
# =============================================
ROOT_JUNK=(
    .ci
    .github
    .gitattributes
    .gitignore
    .git-blame-ignore-revs
    .mailmap
    .clang-format
    .clang-tidy
    .cproject
    .project
    .settings
    CODE_OF_CONDUCT.md
    CONTRIBUTING.md
    README.md
    SECURITY.md
    pyproject.toml
)

for f in "${ROOT_JUNK[@]}"; do
    if [[ -e "$LLVM_ROOT/$f" ]]; then
        rm -rf "$LLVM_ROOT/$f"
        echo "  删除: $f"
    fi
done

echo ""
echo "=== 完成 ==="
echo "剩余目录:"
ls -d "$LLVM_ROOT"/*/