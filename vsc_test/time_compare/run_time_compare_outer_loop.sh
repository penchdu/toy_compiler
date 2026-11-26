#!/bin/bash

SCRIPT_DIR=$(cd $(dirname $BASH_SOURCE) && pwd)
RUNS=${1:-11}

dir_ar=(
	"case_outer_loop_random"
	#"case_outer_loop_random2"
	#case_outer_loop_matrix/chain
	#case_outer_loop_matrix/tree
	#case_outer_loop_matrix/rand
)

for sub in ${dir_ar[@]}; do
    echo ""
    echo "############################################################"
    echo "### time_compare_outer_loop.sh -> $sub"
    echo "############################################################"
    bash $SCRIPT_DIR/time_compare_outer_loop.sh $RUNS $sub
    rc=$?
    if (( rc != 0 )); then
        echo "[WARN] exit=$rc for $sub"
    fi
done

echo ""
echo "=== all done ==="