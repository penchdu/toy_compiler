#!/bin/bash
# run_asm_compare_matrix.sh [filter]
#   Run asm_compare.sh on the chain/tree/rand subdirs of case_outer_loop_matrix
SCRIPT_DIR=$(cd $(dirname $BASH_SOURCE) && pwd)
FILTER=${1:-}

SUBDIRS=(
	case_outer_loop_random
	#case_outer_loop_random2
    case_outer_loop_matrix/chain
    #case_outer_loop_matrix/tree
    #case_outer_loop_matrix/rand
)

for sub in ${SUBDIRS[@]}; do
    echo ""
    echo "############################################################"
    echo "### asm_compare.sh -> $sub"
    echo "############################################################"
    bash $SCRIPT_DIR/asm_compare.sh "$FILTER" $sub || echo "[WARN] asm_compare.sh failed for $sub"
done

echo ""
echo "=== all done ==="