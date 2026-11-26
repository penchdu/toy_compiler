#!/bin/bash
# gen_case_outer3.sh [mode] [start] [end]
#   Generate cases for case_outer_loop3 (var count start..end)
#   mode: var1 | var1.1 | var2 | var4 | all (default all)
#   Same format as case_outer_loop2: starts at v0, init v0 = n+1, first line // loop= comment
DIR=$(cd $(dirname $BASH_SOURCE) && pwd)
OUT_DIR=$DIR/../case_outer_loop3
mkdir -p $OUT_DIR

MODE=${1:-all}
START=${2:-39}
END=${3:-60}

gen() {
    local N=$1
    local MODE=$2
    local DATA=$((N - 1))

    # loop estimate (extrapolated from case_outer_loop2 trend, keeping total runtime constant):
    #   var1/var1.1 each assignment O(1),   total work ~ C/DATA
    #   var2/var4   each assignment O(DATA), total work ~ C/DATA^2
    local loop
    case $MODE in
        var1)   loop=$(( 155073512 / DATA )) ;;
        var1.1) loop=$(( 135923076 / DATA )) ;;
        var2)   loop=$(( 586477844 / (DATA*DATA) )) ;;
        var4)   loop=$(( 171950688 / (DATA*DATA) )) ;;
    esac

    local OUT=$OUT_DIR/${N}${MODE}.c
    {
        echo "// loop=$loop"
        echo "int test(int n)"
        echo "{"

        # --- init: v0 = n+1 ... v(DATA-1) = n+DATA ---
        local i
        for i in $(seq 0 $((DATA-1))); do
            echo "	int v$i = n + $((i+1));"
        done
        echo ""

        # --- body ---
        case $MODE in
            var1)
                for i in $(seq 0 $((DATA-1))); do
                    local j=$(( (i+1) % DATA ))
                    local k=$(( (i+2) % DATA ))
                    echo "	v$i = v$j + v$k;"
                done
                ;;
            var1.1)
                for i in $(seq 0 $((DATA-1))); do
                    local terms=()
                    local j
                    for j in $(seq 0 $((DATA-1))); do
                        [[ $j -ne $i ]] && terms+=(v$j)
                    done
                    local T=${#terms[@]}
                    local k
                    for k in $(seq $((T-1)) -1 1); do
                        local r=$(( RANDOM % (k+1) ))
                        local tmp=${terms[$k]}
                        terms[$k]=${terms[$r]}
                        terms[$r]=$tmp
                    done
                    echo "	v$i = ${terms[0]} + ${terms[1]};"
                done
                ;;
            var2|var4)
                local OPS
                if [[ $MODE == var2 ]]; then
                    OPS=('*' + -)
                else
                    OPS=('*' + - /)
                fi
                local NUM_OPS=${#OPS[@]}
                for i in $(seq 0 $((DATA-1))); do
                    local terms=()
                    local j
                    for j in $(seq 0 $((DATA-1))); do
                        [[ $j -ne $i ]] && terms+=(v$j)
                    done
                    local T=${#terms[@]}
                    local k
                    for k in $(seq $((T-1)) -1 1); do
                        local r=$(( RANDOM % (k+1) ))
                        local tmp=${terms[$k]}
                        terms[$k]=${terms[$r]}
                        terms[$r]=$tmp
                    done
                    local line="	v$i = ${terms[0]}"
                    for k in $(seq 1 $((T-1))); do
                        local op=${OPS[$(( RANDOM % NUM_OPS ))]}
                        line="$line $op ${terms[$k]}"
                    done
                    echo "${line};"
                done
                ;;
        esac

        # --- return ---
        echo -n "	return v0"
        for i in $(seq 1 $((DATA-1))); do
            echo -n " + v$i"
        done
        echo ";"
        echo "}"
    } > $OUT

    echo "  ${N}${MODE}.c"
}

for n in $(seq $START $END); do
    case $MODE in
        all)
            gen $n var1
            gen $n var1.1
            gen $n var2
            gen $n var4
            ;;
        var1)   gen $n var1 ;;
        var1.1) gen $n var1.1 ;;
        var2)   gen $n var2 ;;
        var4)   gen $n var4 ;;
        *)
            echo "usage: $0 [var1|var1.1|var2|var4|all] [start] [end]" >&2
            exit 1
            ;;
    esac
done

echo "done -> $OUT_DIR"