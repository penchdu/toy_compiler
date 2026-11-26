#!/bin/bash
set -e
trap 'echo "[FAIL] line $LINENO: $BASH_COMMAND" >&2' ERR

SCRIPT_DIR="$(dirname "$0")"
SRC_DIR="$SCRIPT_DIR/clang_diff"
DST_DIR="$HOME/clang-20.1.8"

if [ ! -d "$SRC_DIR" ]; then
    echo "ERROR: source dir not found: $SRC_DIR"
    exit 1
fi

if [ ! -d "$DST_DIR" ]; then
    echo "ERROR: dest dir not found: $DST_DIR"
    exit 1
fi

COPIED=0

while IFS= read -r -d '' src; do
    rel="${src#$SRC_DIR/}"
    dst="$DST_DIR/$rel"

    if [ ! -f "$dst" ]; then
        echo "NEW:  $rel"
        mkdir -p "$(dirname "$dst")"
        cp "$src" "$dst"
        COPIED=$((COPIED + 1))
    elif ! cmp -s "$src" "$dst"; then
        echo "CP:   $rel  (content differs)"
        cp "$src" "$dst"
        COPIED=$((COPIED + 1))
    fi
done < <(find "$SRC_DIR" -type f -print0)

if [ "$COPIED" -eq 0 ]; then
    echo "All up to date. Nothing copied."
else
    echo "Copied $COPIED file(s)."
fi