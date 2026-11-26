#!/bin/bash
# diff_all.sh -- 用 git 找出修改/新增的文件, 存到 clang_diff/
set -e
trap 'echo "[FAIL] line $LINENO: $BASH_COMMAND" >&2' ERR

REPO_DIR="$HOME/workspace/vsc/vsc_test/clang-20.1.8"
DIFF_DIR="/mnt/d/workspace/vsc/vsc_test/clang_change"
DST="$DIFF_DIR/clang_diff"

cd "$REPO_DIR"

rm -rf "$DST"
mkdir -p "$DST"

COPIED=0

# 基准 = 第一个 commit (root commit)
# 检测「第一个 commit 之后所有被改动过的文件」：
#   1) $BASE_COMMIT → HEAD 的提交改动（含“改过又还原”的文件）
#   2) HEAD → 当前工作区（含 staged + unstaged）
#   3) 未跟踪的新文件
# 拷贝的内容始终是工作区当前文件，因此改过又还原的文件也会被同步。
BASE_COMMIT=$(git rev-list --max-parents=0 HEAD)

while IFS= read -r file; do
    [[ -z "$file" ]] && continue

    if [ ! -f "$REPO_DIR/$file" ]; then
        echo "  D $file (deleted)"
        continue
    fi

    echo "  M $file"
    mkdir -p "$DST/$(dirname "$file")"
    cp "$REPO_DIR/$file" "$DST/$file"
    COPIED=$((COPIED + 1))

done < <({ git diff --name-only "$BASE_COMMIT" HEAD; git diff --name-only HEAD; git ls-files --others --exclude-standard; } | sort -u)

echo ""
echo "Copied $COPIED file(s) to $DST"
echo "Done."