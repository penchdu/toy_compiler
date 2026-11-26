#!/bin/bash
# asm_compare.sh — compile + count + compare, full run every time
# Run: ./asm_compare.sh [filter] [case_subdir]
#   filter: only process cases whose name contains this string (default "" = all)
#   case_subdir: subdirectory under time_compare/ (default "case1")

set -e
trap 'echo "[FAIL] line $LINENO: $BASH_COMMAND" >&2' ERR

case_subdir=${2:-case_outer_loop_random}

FILTER=${1:-}
# .c suffix (e.g. 22var2.c) = exact match a single case; no suffix = contains match
EXACT=0
if [[ $FILTER == *.c ]]; then
    FILTER=${FILTER%.c}
    EXACT=1
fi

# ---------------------------------------------------------------------------
# Manually edit this array to skip cases (filename "contains" match, e.g. var4 skips all cases whose name contains var4)
# ---------------------------------------------------------------------------
DISABLE=(
    var4
    #case1
)

is_disabled() {
    local name=$1 d
    for d in ${DISABLE[@]}; do
        [[ -n $d && $name == *$d* ]] && return 0
    done
    return 1
}

match_filter() {
    local name=$1
    [[ -z $FILTER ]] && return 0
    if (( EXACT )); then
        [[ $name == $FILTER ]]
    else
        [[ $name == *$FILTER* ]]
    fi
}

SCRIPT_DIR=$(cd $(dirname $BASH_SOURCE) && pwd)
ROOT_DIR=$(cd $SCRIPT_DIR/.. && pwd)
CASE_DIR=$SCRIPT_DIR/$case_subdir
ASM_TMP=$CASE_DIR/asm_compare_tmp

VSC=$ROOT_DIR/vsc/build/vsc
SCORE_CFG=$ROOT_DIR/vsc/score_config.txt

CMP_BASE=clang18
CMP_VSC=vsc_O1
CMP_GCC_O2=gcc_O2

# gcc compile options (unrelated to clang18, defined locally here)
GCC_CC=gcc
GCC_OPT_O2="-O2 -masm=intel -mno-red-zone -fno-asynchronous-unwind-tables"
GCC_NO_IDENT=-fno-ident

. $SCRIPT_DIR/clang18_env.sh
LLVM_CC=$CLANG_CC

GCC_O2_FLAGS="$GCC_OPT_O2 $GCC_NO_IDENT -fsched-pressure"

RESULT_DIR=$CASE_DIR/result
mkdir -p $RESULT_DIR
TIMESTAMP=$(date +%Y%m%d_%H%M%S)
SCRIPT_NAME=$(basename $BASH_SOURCE .sh)
RESULT_FILE=$RESULT_DIR/${SCRIPT_NAME}_$TIMESTAMP.txt
RESULT=

TOT_CLANG=(0 0 0 0 0 0 0 0 0 0)
TOT_VSC=(0 0 0 0 0 0 0 0 0 0)
TOT_GCC_O2=(0 0 0 0 0 0 0 0 0 0)
CLANG_LABEL=$CMP_BASE
GCC_LABEL=$CMP_GCC_O2
VSC_LABEL=$CMP_VSC

echo "=== Step 1: compile $CMP_BASE + $CMP_VSC (filter=${FILTER:-none}, case=$case_subdir) ==="
mkdir -p $ASM_TMP

for case in $(ls -v $CASE_DIR/*.c); do
    [[ ! -f $case ]] && continue
    name=$(basename $case .c)
    match_filter $name || continue
    is_disabled $name && continue

    out=$ASM_TMP/$name
    mkdir -p $out
    cp $case $out/

    clang_as=$out/${name}_${CMP_BASE}.s
    if [[ ! -f $clang_as || ! $clang_as -nt $case ]]; then
        $LLVM_CC $CLANG_FLAGS -S $case -o $clang_as
        sed -i '/^[[:space:]]*\.ident/d
                /^[[:space:]]*\.addrsig/d
                /^[[:space:]]*\.section[[:space:]]*".*note\.GNU-stack/d' $clang_as
        printf "  %-15s %s\n" $name $CLANG_LABEL
    fi

    gcc_as=$out/${name}_${CMP_GCC_O2}.s
    if [[ ! -f $gcc_as || ! $gcc_as -nt $case ]]; then
        $GCC_CC $GCC_O2_FLAGS -S $case -o $gcc_as
        printf "  %-15s %s\n" $name $GCC_LABEL
    fi

    vsc_as=$out/${name}_${CMP_VSC}.s
    cp $SCORE_CFG $out/score_config.txt
    if [[ ! -f $vsc_as || ! $vsc_as -nt $case || $VSC -nt $vsc_as ]]; then
        (cd $out && $VSC $case >/dev/null)
        rm -f $out/a0.s
        if [[ -f $out/a1.s ]]; then
            mv $out/a1.s $vsc_as
            sed -i 's/^[[:space:]]*\.section[[:space:]]*".*note\.GNU-stack/#&/' $vsc_as
            printf "  %-15s %s\n" $name $VSC_LABEL
        else
            echo "[ERR] vsc produced no a1.s for $name" >&2
            exit 1
        fi
    fi
done

echo "=== compare: $CMP_VSC vs $CMP_BASE ==="

echo "=== Step 2: compare ==="

for dir in $(ls -v $ASM_TMP); do
    [[ ! -d $ASM_TMP/$dir ]] && continue
    [[ $dir == count ]] && continue
    match_filter $dir || continue
    is_disabled $dir && continue

    name=$dir
    base_as=$ASM_TMP/$name/${name}_${CMP_BASE}.s
    vsc_as=$ASM_TMP/$name/${name}_${CMP_VSC}.s
    gcc_as=$ASM_TMP/$name/${name}_${CMP_GCC_O2}.s

    if [[ ! -f $base_as ]]; then
        echo WARN: missing $base_as >&2
        continue
    fi
    if [[ ! -f $vsc_as ]]; then
        echo WARN: missing $vsc_as >&2
        continue
    fi
    if [[ ! -f $gcc_as ]]; then
        echo WARN: missing $gcc_as >&2
        continue
    fi

    btype=$([[ $CMP_BASE == *vsc* ]] && echo vsc || echo llvm)
    vtype=$([[ $CMP_VSC == *vsc* ]] && echo vsc || echo llvm)
    base_cnt=$($SCRIPT_DIR/count_asm.py $base_as $btype)
    vsc_cnt=$($SCRIPT_DIR/count_asm.py $vsc_as $vtype)
    gcc_cnt=$($SCRIPT_DIR/count_asm.py $gcc_as gcc)

    base_full=$(echo "$base_cnt" | sed -n 2p)
    vsc_full=$(echo "$vsc_cnt" | sed -n 2p)
    gcc_full=$(echo "$gcc_cnt" | sed -n 2p)

    line1=$(printf "%10s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" "" add sub mul div lea mov st ld st+ld br total)

    read ga gsub gmul gdiv glea gmov gld gst gbr gt <<< "$gcc_full"
    linegcc=$(printf "  %-8s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" \
        $GCC_LABEL $ga $gsub $gmul $gdiv $glea $gmov $gst $gld $((gst + gld)) $gbr $gt)

    read ca csub cmul cdiv clea cmov cld cst cbr ct <<< "$base_full"
    lineclang=$(printf "  %-8s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" \
        $CLANG_LABEL $ca $csub $cmul $cdiv $clea $cmov $cst $cld $((cst + cld)) $cbr $ct)

    read va vsub vmul vdiv vlea vmov vld vst vbr vt <<< "$vsc_full"
    linevsc=$(printf "  %-8s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" \
        $VSC_LABEL $va $vsub $vmul $vdiv $vlea $vmov $vst $vld $((vst + vld)) $vbr $vt)

    TOT_GCC_O2[0]=$((TOT_GCC_O2[0] + ga))
    TOT_GCC_O2[1]=$((TOT_GCC_O2[1] + gsub))
    TOT_GCC_O2[2]=$((TOT_GCC_O2[2] + gmul))
    TOT_GCC_O2[3]=$((TOT_GCC_O2[3] + gdiv))
    TOT_GCC_O2[4]=$((TOT_GCC_O2[4] + glea))
    TOT_GCC_O2[5]=$((TOT_GCC_O2[5] + gmov))
    TOT_GCC_O2[6]=$((TOT_GCC_O2[6] + gst))
    TOT_GCC_O2[7]=$((TOT_GCC_O2[7] + gld))
    TOT_GCC_O2[8]=$((TOT_GCC_O2[8] + gbr))
    TOT_GCC_O2[9]=$((TOT_GCC_O2[9] + gt))
    TOT_CLANG[0]=$((TOT_CLANG[0] + ca))
    TOT_CLANG[1]=$((TOT_CLANG[1] + csub))
    TOT_CLANG[2]=$((TOT_CLANG[2] + cmul))
    TOT_CLANG[3]=$((TOT_CLANG[3] + cdiv))
    TOT_CLANG[4]=$((TOT_CLANG[4] + clea))
    TOT_CLANG[5]=$((TOT_CLANG[5] + cmov))
    TOT_CLANG[6]=$((TOT_CLANG[6] + cst))
    TOT_CLANG[7]=$((TOT_CLANG[7] + cld))
    TOT_CLANG[8]=$((TOT_CLANG[8] + cbr))
    TOT_CLANG[9]=$((TOT_CLANG[9] + ct))
    TOT_VSC[0]=$((TOT_VSC[0] + va))
    TOT_VSC[1]=$((TOT_VSC[1] + vsub))
    TOT_VSC[2]=$((TOT_VSC[2] + vmul))
    TOT_VSC[3]=$((TOT_VSC[3] + vdiv))
    TOT_VSC[4]=$((TOT_VSC[4] + vlea))
    TOT_VSC[5]=$((TOT_VSC[5] + vmov))
    TOT_VSC[6]=$((TOT_VSC[6] + vst))
    TOT_VSC[7]=$((TOT_VSC[7] + vld))
    TOT_VSC[8]=$((TOT_VSC[8] + vbr))
    TOT_VSC[9]=$((TOT_VSC[9] + vt))

    printf "%s\n" "$name"
    printf "%s\n" "$line1"
    printf "%s\n" "$linegcc"
    printf "%s\n" "$lineclang"
    printf "%s\n" "$linevsc"
    printf "\n"
    RESULT+=$name$'\n'$line1$'\n'$linegcc$'\n'$lineclang$'\n'$linevsc$'\n\n'
done

diff_vs_clang=(0 0 0 0 0 0 0 0 0 0)
for i in 0 1 2 3 4 5 6 7 8 9; do
    diff_vs_clang[i]=$((TOT_VSC[i] - TOT_CLANG[i]))
done

diff_vs_gcc=(0 0 0 0 0 0 0 0 0 0)
for i in 0 1 2 3 4 5 6 7 8 9; do
    diff_vs_gcc[i]=$((TOT_VSC[i] - TOT_GCC_O2[i]))
done

sep=--------------------------------------------------------------------------------
sum_hdr=$(printf "%-10s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" TOTAL: add sub mul div lea mov st ld st+ld br total)
sum_gcc=$(printf "  %-8s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" \
    $GCC_LABEL ${TOT_GCC_O2[0]} ${TOT_GCC_O2[1]} ${TOT_GCC_O2[2]} ${TOT_GCC_O2[3]} ${TOT_GCC_O2[4]} ${TOT_GCC_O2[5]} ${TOT_GCC_O2[6]} ${TOT_GCC_O2[7]} $((TOT_GCC_O2[6] + TOT_GCC_O2[7])) ${TOT_GCC_O2[8]} ${TOT_GCC_O2[9]})
sum_base=$(printf "  %-8s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" \
    $CLANG_LABEL ${TOT_CLANG[0]} ${TOT_CLANG[1]} ${TOT_CLANG[2]} ${TOT_CLANG[3]} ${TOT_CLANG[4]} ${TOT_CLANG[5]} ${TOT_CLANG[6]} ${TOT_CLANG[7]} $((TOT_CLANG[6] + TOT_CLANG[7])) ${TOT_CLANG[8]} ${TOT_CLANG[9]})
sum_vsc=$(printf "  %-8s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" \
    $VSC_LABEL ${TOT_VSC[0]} ${TOT_VSC[1]} ${TOT_VSC[2]} ${TOT_VSC[3]} ${TOT_VSC[4]} ${TOT_VSC[5]} ${TOT_VSC[6]} ${TOT_VSC[7]} $((TOT_VSC[6] + TOT_VSC[7])) ${TOT_VSC[8]} ${TOT_VSC[9]})
sum_diff=$(printf "  %-8s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" \
    diff ${diff_vs_clang[0]} ${diff_vs_clang[1]} ${diff_vs_clang[2]} ${diff_vs_clang[3]} ${diff_vs_clang[4]} ${diff_vs_clang[5]} ${diff_vs_clang[6]} ${diff_vs_clang[7]} $((diff_vs_clang[6] + diff_vs_clang[7])) ${diff_vs_clang[8]} ${diff_vs_clang[9]})
sum_diff_gcc=$(printf "  %-8s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" \
    diff ${diff_vs_gcc[0]} ${diff_vs_gcc[1]} ${diff_vs_gcc[2]} ${diff_vs_gcc[3]} ${diff_vs_gcc[4]} ${diff_vs_gcc[5]} ${diff_vs_gcc[6]} ${diff_vs_gcc[7]} $((diff_vs_gcc[6] + diff_vs_gcc[7])) ${diff_vs_gcc[8]} ${diff_vs_gcc[9]})
sum_hdr_gcc=$(printf "%-10s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" TOTAL: add sub mul div lea mov st ld st+ld br total)

# --- Block 1: vsc vs clang18 ---
printf "%s\n" "$sep"
printf "%s\n" "$sum_hdr"
printf "%s\n" "$sum_base"
printf "%s\n" "$sum_vsc"
printf "%s\n" "$sum_diff"
printf "\n"

# --- Block 2: vsc vs gcc_O2 ---
printf "%s\n" "$sep"
printf "%s\n" "$sum_hdr_gcc"
printf "%s\n" "$sum_gcc"
printf "%s\n" "$sum_vsc"
printf "%s\n" "$sum_diff_gcc"
printf "\n"

printf "%s\n" "$RESULT" > $RESULT_FILE
{
    printf "%s\n" "$sep"
    printf "%s\n" "$sum_hdr"
    printf "%s\n" "$sum_base"
    printf "%s\n" "$sum_vsc"
    printf "%s\n" "$sum_diff"
    printf "%s\n" "$sep"
    printf "%s\n" "$sum_hdr_gcc"
    printf "%s\n" "$sum_gcc"
    printf "%s\n" "$sum_vsc"
    printf "%s\n" "$sum_diff_gcc"
} >> $RESULT_FILE
{
    printf "\n"
    echo "=== score_config.txt ==="
    cat $SCORE_CFG
} >> $RESULT_FILE

if [[ -z $FILTER ]]; then
    diff_total=${diff_vs_clang[9]}
    if (( diff_total <= 0 )); then
        sign=-
        val=$(( -diff_total ))
    else
        sign=+
        val=$diff_total
    fi
    FINAL_FILE=$RESULT_DIR/${SCRIPT_NAME}_${TIMESTAMP}${sign}${val}.txt
    mv $RESULT_FILE $FINAL_FILE
fi