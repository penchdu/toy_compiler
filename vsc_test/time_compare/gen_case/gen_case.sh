#!/bin/bash
# gen_case.sh N [var|var_1|var2|var4]
# N       = total vars (including n), DATA = N-1
# var     : 2-term chain,  operators: +
# var_1   : 2-term random, operators: +
# var2    : all N-1 terms,  operators: * + -
# var4    : all N-1 terms,  operators: * + - /

N=$1
DATA=$((N - 1))
MODE=${2:-var}
DIR=$(cd $(dirname $BASH_SOURCE) && pwd)
CASE_DIR=$DIR/gen_case_tmp
mkdir -p $CASE_DIR

case $MODE in
    var)
        OPS=(+)
        TERMS_PER_LINE=2
        SUFFIX=var_a
        ;;
    var_1)
        OPS=(+)
        TERMS_PER_LINE=2
        SUFFIX=var_a.1
        ;;
    var2)
        OPS=('*' + -)
        TERMS_PER_LINE=$DATA
        SUFFIX=var_asm
        ;;
    var4)
        OPS=('*' + - /)
        TERMS_PER_LINE=$DATA
        SUFFIX=var_asmd
        ;;
    *)
        echo "usage: $0 N [var|var_1|var2|var4]" >&2
        exit 1
        ;;
esac

if (( DATA < 2 )); then
    exit 0
fi

# cap TERMS_PER_LINE to available other vars
if (( TERMS_PER_LINE > DATA - 1 )); then
    TERMS_PER_LINE=$((DATA - 1))
fi

NUM_OPS=${#OPS[@]}
OUT=$CASE_DIR/${N}${SUFFIX}.c

{
    echo "int test(int n)"
    echo "{"

    # --- init ---
    for i in $(seq 1 $DATA); do
        echo "	int v$i = n + $i;"
    done
    echo ""

    # --- body ---
    if [[ $MODE == var ]]; then
        # chain: sliding window
        for i in $(seq 1 $DATA); do
            j=$(( i % DATA + 1 ))
            k=$(( (i+1) % DATA + 1 ))
            echo "	v$i = v$j + v$k;"
        done
    else
        # random: pick TERMS_PER_LINE variables from all others
        for i in $(seq 1 $DATA); do
            terms=()
            for j in $(seq 1 $DATA); do
                if [[ $j -ne $i ]]; then
                    terms+=(v$j)
                fi
            done
            T=${#terms[@]}
            for k in $(seq $((T-1)) -1 1); do
                r=$(( RANDOM % (k+1) ))
                tmp=${terms[$k]}
                terms[$k]=${terms[$r]}
                terms[$r]=$tmp
            done
            line="	v$i = ${terms[0]}"
            for k in $(seq 1 $((TERMS_PER_LINE-1))); do
                op=${OPS[$(( RANDOM % NUM_OPS ))]}
                line="$line $op ${terms[$k]}"
            done
            echo "${line};"
        done
    fi

    # --- return ---
    echo -n "	return v1"
    for i in $(seq 2 $DATA); do
        echo -n " + v$i"
    done
    echo ";"
    echo "}"
} > $OUT

echo "  ${N}${SUFFIX}.c"