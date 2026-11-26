#!/bin/bash
# gen_case_outer_matrix.sh [start] [end] [groups] [depth] [mul]
#   Generate matrix-style cases for case_outer_loop_matrix (var count start..end, with int param n)
#
#   Four orthogonal dimensions:
#     - var count N      : start..end (register pressure, sweeps past the 16 GPR threshold)
#     - random groups    : each group re-seeds independently to cancel random noise (default 1)
#     - dependency depth : chain | tree | rand  (see below)
#     - multiply ratio   : 0..99, percentage of '*' operators, the rest split +/- evenly (default 33)
#
#   depth dependency structures:
#     chain : lvalue cycles sequentially, first rhs operand forced = previous lvalue -> one long dep chain
#             (critical path = stmt count, lowest ILP, lowest register pressure)
#     tree  : lvalue cycles sequentially, rhs only picked from "not-yet-written initial leaves" -> first N are a wide tree
#             (shallow critical path, high ILP, high register pressure; degenerates to random once leaves run out)
#     rand  : random lvalue + random rhs (current, in between the two)
#
#   Each case:
#     - exactly one int param n, used only for variable initialization
#     - var count N (incl. n), DATA = N-1 data variables v0..v(DATA-1)
#     - operators only + - * (weighted by mul), no division
#     - stmt count = 3*N
#     - first line // loop= iteration count
#     - return sum of all variables
#   Random seed: seed $RANDOM from kernel entropy pool /dev/urandom, so every run produces fully different cases
DIR=$(cd $(dirname $BASH_SOURCE) && pwd)
START=${1:-9}
END=${2:-63}
NGROUPS=${3:-1}
DEPTH=${4:-rand}
MUL=${5:-33}

case $DEPTH in
    chain|tree|rand) ;;
    *) echo "[ERR] depth must be chain|tree|rand, got: $DEPTH" >&2; exit 1 ;;
esac
OUT_DIR=$DIR/../case_outer_loop_matrix/$DEPTH
mkdir -p $OUT_DIR
if [[ ! $MUL =~ ^[0-9]+$ ]] || (( MUL < 0 || MUL >= 100 )); then
    echo "[ERR] mul must be an integer 0..99 (excl. 100), got: $MUL" >&2; exit 1
fi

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

# pick operator by mul weight: '*' takes mul%, '+' and - each take (100-mul)/2%
pick_op() {
    local r=$(( RANDOM % 100 ))
    if (( r < MUL )); then
        echo '*'
    elif (( r < MUL + (100 - MUL) / 2 )); then
        echo '+'
    else
        echo -
    fi
}

# random rhs operand count: 2..DATA
pick_cnt() {
    local DATA=$1
    if (( DATA >= 2 )); then
        echo $(( RANDOM % (DATA - 1) + 2 ))
    else
        echo 2
    fi
}

# loop calibration: keep total runtime constant
#   avg operands per stmt ~ DATA/2, stmt count ~ 3*(DATA+1)
#   total work ~ 1.5*DATA*(DATA+1), so loop ~ C / (DATA*(DATA+1))
pick_loop() {
    local DATA=$1
    local denom=$(( DATA * (DATA + 1) ))
    [[ $denom -lt 1 ]] && denom=1
    local loop=$(( 390985229 / denom ))
    [[ $loop -lt 1 ]] && loop=1
    echo $loop
}

gen_chain() {
    local N=$1 SFX=$2
    local DATA=$((N - 1))
    local STMTS=$((3 * N))
    local loop=$(pick_loop $DATA)
    local OUT=$OUT_DIR/${N}var_chain${MUL}${SFX}.c
    {
        echo "// loop=$loop"
        echo "int test(int n)"
        echo "{"
        local i
        for i in $(seq 0 $((DATA-1))); do
            echo "	int v$i = n + $((i+1));"
        done
        echo ""
        local current=0
        local s
        for s in $(seq 1 $STMTS); do
            local lv=$current
            local prev=$(( (current - 1 + DATA) % DATA ))
            local line="	v$lv = v$prev"
            local cnt=$(pick_cnt $DATA)
            local k
            for k in $(seq 2 $cnt); do
                line="$line $(pick_op) v$(( RANDOM % DATA ))"
            done
            echo "${line};"
            current=$(( (current + 1) % DATA ))
        done
        echo ""
        echo -n "	return v0"
        for i in $(seq 1 $((DATA-1))); do
            echo -n " + v$i"
        done
        echo ";"
        echo "}"
    } > $OUT
    echo "  ${N}var_chain${MUL}${SFX}.c (loop=$loop, stmts=$STMTS)"
}

gen_tree() {
    local N=$1 SFX=$2
    local DATA=$((N - 1))
    local STMTS=$((3 * N))
    local loop=$(pick_loop $DATA)
    local OUT=$OUT_DIR/${N}var_tree${MUL}${SFX}.c
    {
        echo "// loop=$loop"
        echo "int test(int n)"
        echo "{"
        local i
        for i in $(seq 0 $((DATA-1))); do
            echo "	int v$i = n + $((i+1));"
        done
        echo ""
        local current=0
        local used=""   # written-variable list (space separated), used to exclude leaves
        local s
        for s in $(seq 1 $STMTS); do
            local lv=$current
            used="$used $lv"
            # collect leaf variables "not yet written"; fall back to all variables once exhausted
            local cand=()
            for i in $(seq 0 $((DATA-1))); do
                case " $used " in
                    *" $i "*) ;;
                    *) cand+=($i) ;;
                esac
            done
            if (( ${#cand[@]} == 0 )); then
                cand=($(seq 0 $((DATA-1))))
            fi
            local line="	v$lv = v${cand[$((RANDOM % ${#cand[@]}))]}"
            local cnt=$(pick_cnt $DATA)
            local k
            for k in $(seq 2 $cnt); do
                line="$line $(pick_op) v${cand[$((RANDOM % ${#cand[@]}))]}"
            done
            echo "${line};"
            current=$(( (current + 1) % DATA ))
        done
        echo ""
        echo -n "	return v0"
        for i in $(seq 1 $((DATA-1))); do
            echo -n " + v$i"
        done
        echo ";"
        echo "}"
    } > $OUT
    echo "  ${N}var_tree${MUL}${SFX}.c (loop=$loop, stmts=$STMTS)"
}

gen_rand() {
    local N=$1 SFX=$2
    local DATA=$((N - 1))
    local STMTS=$((3 * N))
    local loop=$(pick_loop $DATA)
    local OUT=$OUT_DIR/${N}var_rand${MUL}${SFX}.c
    {
        echo "// loop=$loop"
        echo "int test(int n)"
        echo "{"
        local i
        for i in $(seq 0 $((DATA-1))); do
            echo "	int v$i = n + $((i+1));"
        done
        echo ""
        local s
        for s in $(seq 1 $STMTS); do
            local lv=$(( RANDOM % DATA ))
            local line="	v$lv = v$(( RANDOM % DATA ))"
            local cnt=$(pick_cnt $DATA)
            local k
            for k in $(seq 2 $cnt); do
                line="$line $(pick_op) v$(( RANDOM % DATA ))"
            done
            echo "${line};"
        done
        echo ""
        echo -n "	return v0"
        for i in $(seq 1 $((DATA-1))); do
            echo -n " + v$i"
        done
        echo ";"
        echo "}"
    } > $OUT
    echo "  ${N}var_rand${MUL}${SFX}.c (loop=$loop, stmts=$STMTS)"
}

for g in $(seq 1 $NGROUPS); do
    reseed $g
    SFX=""
    if (( NGROUPS > 1 )); then
        SFX="_g${g}"
    fi
    for n in $(seq $START $END); do
        case $DEPTH in
            chain) gen_chain $n $SFX ;;
            tree)  gen_tree  $n $SFX ;;
            rand)  gen_rand  $n $SFX ;;
        esac
    done
done

echo "done -> $OUT_DIR"