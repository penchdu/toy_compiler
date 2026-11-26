#!/bin/bash
# gen_case_outer4.sh [start] [end]
#   Generate random cases for case_outer_loop4 (var count start..end, with int param n)
#   Each case:
#     - exactly one int param n, used only for variable initialization
#     - var count N (incl. n), DATA = N-1 data variables v0..v(DATA-1)
#     - operators only + - *
#     - stmt count = 3*N, random lvalue, random rhs operand count/operands/operators
#     - first line // loop= iteration count
#     - return sum of all variables
DIR=$(cd $(dirname $BASH_SOURCE) && pwd)
OUT_DIR=$DIR/../case_outer_loop4
mkdir -p $OUT_DIR

START=${1:-2}
END=${2:-60}

OPS=('*' + -)
NUM_OPS=${#OPS[@]}

gen() {
    local N=$1
    local DATA=$((N - 1))
    local STMTS=$((3 * N))

    # loop calibration: keep total runtime constant
    #   avg operands per stmt ~ DATA/2, stmt count ~ 3*(DATA+1)
    #   total work ~ 1.5*DATA*(DATA+1), so loop ~ C / (DATA*(DATA+1))
    local denom=$((DATA * (DATA + 1)))
    [[ $denom -lt 1 ]] && denom=1
    local loop=$((390985229 / denom))
    [[ $loop -lt 1 ]] && loop=1

    local OUT=$OUT_DIR/${N}var_rand.c
    {
        echo "// loop=$loop"
        echo "int test(int n)"
        echo "{"

        # --- init: n only participates in initialization ---
        local i
        for i in $(seq 0 $((DATA-1))); do
            echo "	int v$i = n + $((i+1));"
        done
        echo ""

        # --- body: statements fully random ---
        local s
        for s in $(seq 1 $STMTS); do
            local lv=$(( RANDOM % DATA ))
            # random rhs operand count: 2..DATA (at least 2, guaranteeing an operator)
            local cnt
            if (( DATA >= 2 )); then
                cnt=$(( RANDOM % (DATA - 1) + 2 ))
            else
                cnt=2
            fi
            local line="	v$lv = v$(( RANDOM % DATA ))"
            local k
            for k in $(seq 2 $cnt); do
                local op=${OPS[$(( RANDOM % NUM_OPS ))]}
                line="$line $op v$(( RANDOM % DATA ))"
            done
            echo "${line};"
        done

        # --- return sum of all variables ---
        echo -n "	return v0"
        for i in $(seq 1 $((DATA-1))); do
            echo -n " + v$i"
        done
        echo ";"
        echo "}"
    } > $OUT

    echo "  ${N}var_rand.c (loop=$loop, stmts=$STMTS)"
}

for n in $(seq $START $END); do
    gen $n
done

echo "done -> $OUT_DIR"