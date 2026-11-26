#!/bin/bash
# gen_case_outer_random2.sh [start] [end] [groups] [sfx_tag]
#   Generate random cases for case_outer_loop_random2 (var count start..end, with int param n)
#   groups : how many groups to generate (default 1); when >1 each group appends _<sfx_tag><group_no>
#   sfx_tag: group-number prefix (default g), e.g. groups=9 -> {N}var_rand_g1.c .. g9.c
#   Each case:
#     - exactly one int param n, used only for variable initialization
#     - var count N (incl. n), DATA = N-1 data variables v0..v(DATA-1)
#     - operators only + - *
#     - stmt count = 3*N, random lvalue, random rhs operand count/operands/operators
#     - first line // loop= iteration count
#     - return sum of all variables
#   Random seed: seed $RANDOM from kernel entropy pool /dev/urandom, so every run produces
#     fully different cases (avoids bash default auto-seed so short repeated runs don't repeat)
DIR=$(cd $(dirname $BASH_SOURCE) && pwd)
OUT_DIR=$DIR/../case_outer_loop_random2
mkdir -p $OUT_DIR

START=${1:-9}
END=${2:-63}
NGROUPS=${3:-1}
SFX_TAG=${4:-g}

# ---------------------------------------------------------------------------
# Random seed -- guarantee true randomness
#   Priority: /dev/urandom (kernel entropy pool, true random) -> nanosecond timestamp ^ PID (fallback)
#   Re-seed per group so different groups get fully different sequences
# ---------------------------------------------------------------------------
reseed() {
    local g=$1
    local s=$(od -An -N4 -tu4 /dev/urandom 2>/dev/null | tr -d ' ')
    if [[ -z $s ]]; then
        s=$(( $(date +%s%N) ^ ($$ + g) ))
    fi
    RANDOM=$s
}

OPS=('*' '+' '-')
NUM_OPS=${#OPS[@]}

gen() {
    local N=$1
    local SFX=$2
    local DATA=$((N - 1))
    local STMTS=$((3 * N))

    # loop calibration: keep total runtime constant
    #   avg operands per stmt ~ DATA/2, stmt count ~ 3*(DATA+1)
    #   total work ~ 1.5*DATA*(DATA+1), so loop ~ C / (DATA*(DATA+1))
    local denom=$((DATA * (DATA + 1)))
    [[ $denom -lt 1 ]] && denom=1
    local loop=$((390985229 / denom))
    [[ $loop -lt 1 ]] && loop=1

    local OUT=$OUT_DIR/${N}var_rand${SFX}.c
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

    echo "  ${N}var_rand${SFX}.c (loop=$loop, stmts=$STMTS)"
}

for g in $(seq 1 $NGROUPS); do
    reseed $g
    SFX=""
    if (( NGROUPS > 1 )); then
        SFX="_${SFX_TAG}${g}"
    fi
    for n in $(seq $START $END); do
        gen $n $SFX
    done
done

echo "done -> $OUT_DIR"