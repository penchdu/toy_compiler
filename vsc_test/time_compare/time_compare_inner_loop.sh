#!/bin/bash
# time_compare_inner_loop.sh - Linux: single-call harness timing for case_inner_loop/
# Prerequisite: ./gen_all_asm.sh has populated ./case_inner_loop/gen_all_asm_tmp/
# Usage:       ./time_compare_inner_loop.sh [runs] [filter]
#   runs    : timed iterations per case, take median (default 11)
#   filter  : only test cases whose filename starts with this string (default "" = all)

RUNS=${1:-11}
FILTER=${2:-}
CPUFREQ_PCT=100
DISABLE=

# Linux int divide-by-zero -> SIGFPE(8), shell exit code = 128 + 8 = 136
DIV0_EXIT=136
CPU_CORE=0

SCRIPT_DIR=$(cd "$(dirname $BASH_SOURCE)" && pwd)
CASE="case_inner_loop"
CASE_DIR=$SCRIPT_DIR/$CASE
SCRIPT_NAME=$(basename $BASH_SOURCE .sh)
TMP_DIR=$CASE_DIR/gen_all_asm_tmp
HARNESS=$SCRIPT_DIR/harness_inner_loop_linux.c
RESULT_DIR=$CASE_DIR/result
mkdir -p $RESULT_DIR
LOG_FILE="$RESULT_DIR/${SCRIPT_NAME}_$(date +%Y%m%d_%H%M%S).txt"
: > $LOG_FILE

log() {
    printf '%s\n' "$1" | tee -a $LOG_FILE
}

# ---- lock CPU frequency (best effort; needs root for sysfs writes) ----
lock_cpu_freq() {
    local pct=$1 core=$2
    local dir="/sys/devices/system/cpu/cpu$core/cpufreq"
    if [[ ! -d $dir ]]; then
        log "  [warn: no cpufreq sysfs for core $core; skip freq lock]"
        return 0
    fi
    if (( pct >= 100 )); then
        if echo performance > $dir/scaling_governor 2>/dev/null; then
            log "  [power: performance governor (${pct}%) on core $core]"
        else
            log "  [warn: failed to set performance governor (need root?)]"
        fi
    else
        local max_khz
        max_khz=$(cat $dir/cpuinfo_max_freq 2>/dev/null || cat $dir/scaling_max_freq 2>/dev/null || echo 0)
        if (( max_khz > 0 )); then
            local target=$(( max_khz * pct / 100 ))
            echo userspace > $dir/scaling_governor 2>/dev/null
            echo $target > $dir/scaling_setspeed 2>/dev/null
            log "  [power: userspace governor locked to ~$((target / 1000)) MHz (${pct}%) on core $core]"
        else
            log "  [warn: cannot determine max freq; skip freq lock]"
        fi
    fi
}

# ---- high priority: needs root to raise niceness ----
HIGH_PRIO=1
if nice -n -20 true 2>&1 | grep -q niceness; then
    HIGH_PRIO=0
    log "  [warn: cannot raise priority (need root); timing at normal priority]"
fi

run_pinned() {
    if (( HIGH_PRIO )); then
        taskset -c $CPU_CORE nice -n -20 "$@" 2>&1
    else
        taskset -c $CPU_CORE "$@" 2>&1
    fi
}

# ---- timed run: warmup + $RUNS iterations, return median ms ----
# sets globals T_TIME / T_RESULT
time_exe() {
    local exe=$1
    local name; name=$(basename $exe)
    T_TIME="--"
    T_RESULT="--"
    [[ -f $exe ]] || return

    local w out rc line
    for ((w = 0; w < 3; w++)); do
        out=$(run_pinned $exe)
        rc=$?
        if (( rc == DIV0_EXIT )); then
            log "    [div0 skip $name]"
            return
        fi
        while IFS= read -r line; do
            if [[ $line =~ ^[[:space:]]*[0-9.]+[[:space:]]*$ || $line =~ ^Result: ]]; then
                :
            else
                log "    [warmup $name]: $line"
            fi
        done <<< "$out"
    done

    local -a tms=()
    local last=0 r ms raw
    for ((r = 0; r < RUNS; r++)); do
        out=$(run_pinned $exe)
        rc=$?
        if (( rc == DIV0_EXIT )); then
            log "    [div0 skip $name]"
            T_TIME="--"
            T_RESULT="--"
            return
        fi
        raw=$(grep -m1 -E '^Result:' <<< "$out")
        if [[ -n $raw ]]; then
            last=$(sed -E 's/^Result:[[:space:]]*(-?[0-9]+)[[:space:]]+[0-9.]+.*/\1/' <<< "$raw")
            ms=$(sed -E 's/^Result:[[:space:]]*-?[0-9]+[[:space:]]+([0-9.]+).*/\1/' <<< "$raw")
            tms+=($ms)
        else
            log "    [no ms output from $name] (exit=$rc): $out"
        fi
    done

    if (( ${#tms[@]} == 0 )); then
        log "    [no valid timing data from $name]"
        T_TIME="--"
        T_RESULT=$last
        return
    fi

    local n=${#tms[@]}
    local sorted med
    sorted=$(printf '%s\n' ${tms[@]} | sort -n)
    med=$(sed -n "$((n / 2 + 1))p" <<< "$sorted")
    T_TIME=$med
    T_RESULT=$last
}

fmt_ms() {
    local v=$1
    if [[ $v == "--" ]]; then echo "--"; return; fi
    awk -v v=$v 'BEGIN{printf "%.0f", v}'
}

read_count_loop() {
    local name=$1
    local path=$TMP_DIR/count/$name
    if [[ -f $path ]]; then
        local raw; raw=$(tr -d '\r' < $path | sed 's/^[[:space:]]*//;s/[[:space:]]*$//')
        if [[ -z $raw ]]; then
            echo "?/?/?"
            return
        fi
        if [[ $raw =~ ^([^[:space:]]+)[[:space:]]+([^[:space:]]+)$ ]]; then
            echo ${BASH_REMATCH[1]}
        else
            echo $raw
        fi
    else
        echo "?/?/?"
    fi
}

# ===========================================================================
# main
# ===========================================================================
nproc_count=$(nproc)
# auto-pick a valid core when the requested/default one is out of range
if (( CPU_CORE < 0 || CPU_CORE >= nproc_count )); then
    log "  [auto core: $CPU_CORE out of range (0..$((nproc_count - 1))), using core 0]"
    CPU_CORE=0
fi

lock_cpu_freq $CPUFREQ_PCT $CPU_CORE

variants_txt=$TMP_DIR/variants.txt

mkdir -p $TMP_DIR
rm -f $variants_txt

log "  [gen] ./gen_all_asm.sh $CASE $FILTER ..."
log "=== Generating .s (test func only, -mno-red-zone, no .cfi/.ident) ==="
bash $SCRIPT_DIR/gen_all_asm.sh $CASE $FILTER
if (( $? != 0 )); then
    log "  [ERROR: gen_all_asm.sh failed]"
    exit 1
fi
log "  done."

log "================================================================"
log "  VSC vs gcc vs LLVM - Linux native ($RUNS runs)"
log "  $(date)"
log "================================================================"

# ---- print enabled LLVM passes from passes.txt (written by gen_all_asm.sh) ----
passes_file=$TMP_DIR/passes.txt
on_passes=()
if [[ -f $passes_file ]]; then
    while IFS= read -r p; do
        [[ -z ${p//[[:space:]]/} ]] && continue
        on_passes+=("$(echo $p | sed 's/^[[:space:]]*//;s/[[:space:]]*$//')")
    done < $passes_file
fi
if (( ${#on_passes[@]} > 0 )); then
    passes_str=$(printf ', %s' ${on_passes[@]}); passes_str=${passes_str#', '}
    log "  [LLVM passes ON (${#on_passes[@]})]: $passes_str"
else
    log "  [LLVM passes ON (0)]: none"
fi

if [[ ! -f $variants_txt ]]; then
    log "  [ERROR: $variants_txt not found]"
    exit 1
fi
mapfile -t variants < <(grep -v '^[[:space:]]*$' $variants_txt | sed 's/[[:space:]]//g')
n_variants=${#variants[@]}
if (( n_variants < 2 )); then
    log "  [ERROR: need at least 2 variants, got $n_variants]"
    exit 1
fi
cmpBase=${variants[$((n_variants - 2))]}
cmpVsc=${variants[$((n_variants - 1))]}
variants_str=$(printf ', %s' ${variants[@]}); variants_str=${variants_str#', '}
log "  [variants: $variants_str | compare: ${cmpVsc} vs ${cmpBase}]"
log ""

if [[ -n $DISABLE ]]; then
    log "  [disable: skip cases whose filename matches '*$DISABLE*']"
fi

pin_affinity=$(( 1 << CPU_CORE ))
log "  [pinned to core $CPU_CORE, affinity=$pin_affinity]"

fmt="| %-10s | %-6s"
for v in ${variants[@]}; do fmt+=" | %-${#v}s"; done
fmt+=" | %-13s | %-13s | %s"

header_labels=("case" "vs c18")
for v in ${variants[@]}; do header_labels+=($v); done
header_labels+=(${cmpBase}-asm ${cmpVsc}-asm "")
log "$(printf "$fmt" "${header_labels[@]}")"

dash=("----------" "------")
for v in ${variants[@]}; do dash+=("$(printf '%*s' ${#v} '' | tr ' ' -)"); done
dash+=("-------------" "-------------" "")
log "$(printf "$fmt" "${dash[@]}")"

summary_win=0; summary_win_star=0; summary_tie=0; summary_fail=0; summary_other=0

declare -A times_time times_result

while read -r f; do
    c=${f%.c}

    if [[ -n $FILTER && $c != $FILTER* ]]; then continue; fi
    if [[ -n $DISABLE && $c == *$DISABLE* ]]; then continue; fi

    dir=$TMP_DIR/$c
    [[ -d $dir ]] || continue

    cDisplay=$c
    (( ${#cDisplay} > 15 )) && cDisplay=${cDisplay:0:15}

    # ---- strip ELF directives, then assemble + link .s -> native binary ----
    for v in ${variants[@]}; do
        s=$dir/${c}_${v}.s
        exe=$dir/${c}_${v}
        [[ -f $s ]] || continue
        if [[ -f $exe && $exe -nt $s && $exe -nt $HARNESS ]]; then
            continue
        fi
        stripS=$dir/${c}_${v}_strip.s
        sed -E '/^[[:space:]]*\.(type|size)[[:space:]]/d;
                /^[[:space:]]*\.cfi_/d;
                /^[[:space:]]*\.section[[:space:]]+.*\.note\.GNU-stack/d;
                /^[[:space:]]*\.section[[:space:]]+\.note\.GNU-property/d;
                /^[[:space:]]*\.addrsig/d;
                /^[[:space:]]*\.ident/d' $s > $stripS
        if ! gcc $HARNESS $stripS -o $exe 2>$dir/${c}_${v}.gcc.err; then
            log "    ! compile ${c}_${v}.s failed:"
            while IFS= read -r el; do log "      $el"; done < $dir/${c}_${v}.gcc.err
        fi
        rm -f $stripS $dir/${c}_${v}.gcc.err
    done

    # ---- div0 pre-check via gcc_O0 (unpinned, mirrors PowerShell) ----
    g0exe=$dir/${c}_gcc_O0
    if [[ -f $g0exe ]]; then
        $g0exe >/dev/null 2>&1
        if (( $? == DIV0_EXIT )); then
            log "| ${c}  | SKIP (div0) |"
            continue
        fi
    fi

    # ---- time each variant (pinned) ----
    for v in ${variants[@]}; do
        time_exe $dir/${c}_${v}
        times_time[$v]=$T_TIME
        times_result[$v]=$T_RESULT
    done

    base_loop=$(read_count_loop ${c}_${cmpBase}.count)
    vsc_loop=$(read_count_loop ${c}_${cmpVsc}.count)

    baseTime=${times_time[$cmpBase]}
    vscTime=${times_time[$cmpVsc]}

    if [[ $vscTime == "--" || $baseTime == "--" ]]; then
        ratio="--"
        flag=""
    else
        IFS='|' read -r ratio flag < <(awk -v v=$vscTime -v b=$baseTime -v vres=${times_result[$cmpVsc]} -v g0=${times_result[gcc_O0]} 'BEGIN{
            r = v / b * 100;
            ratio = sprintf("%.1f%%", r);
            if (vres != g0) f = "FAIL";
            else if (v < b * 0.98) f = "WIN";
            else if (v <= b * 1.02) f = "TIE";
            else f = "";
            print ratio "|" f;
        }')
    fi

    gccO2Time=${times_time[gcc_O2]}
    if [[ $flag == "WIN" && $gccO2Time != "--" ]] && awk -v v=$vscTime -v g=$gccO2Time 'BEGIN{exit !(v < g)}'; then
        flag=${flag}*
    fi

    case $flag in
        "") flagDisplay="";;
        *)  flagDisplay="  $flag";;
    esac

    row=($cDisplay $ratio)
    for v in ${variants[@]}; do row+=("$(fmt_ms ${times_time[$v]})"); done
    row+=($base_loop $vsc_loop "$flagDisplay")
    log "$(printf "$fmt" "${row[@]}")"

    if [[ $flag == "FAIL" ]]; then
        fr=""
        for v in ${variants[@]}; do fr+="$v=${times_result[$v]} "; done
        log "    [FAIL] $fr"
    fi

    if [[ $flag == "WIN" ]]; then summary_win=$((summary_win + 1))
    elif [[ $flag == "WIN*" ]]; then summary_win_star=$((summary_win_star + 1))
    elif [[ $flag == "TIE" ]]; then summary_tie=$((summary_tie + 1))
    elif [[ $flag == "FAIL" ]]; then summary_fail=$((summary_fail + 1))
    else summary_other=$((summary_other + 1)); fi
done < <(find $CASE_DIR -maxdepth 1 -name '*.c' -printf '%f\n' \
    | awk '{ if (match($0, /^[0-9]+/)) p = substr($0, RSTART, RLENGTH) + 0; else p = 0; print p "\t" $0 }' \
    | sort -k1,1n -k2,2 | cut -f2-)

log ""
log "================================================================"
log "  Done: $(date)"
if [[ -z $FILTER ]]; then
    log "------------------------------------------------"
    total=$((summary_win + summary_win_star + summary_tie + summary_fail + summary_other))
    log "  Summary (${cmpVsc} vs ${cmpBase}):"
    log "    WIN  = $((summary_win + summary_win_star))"
    log "    TIE  = $summary_tie"
    log "    WIN* = $summary_win_star"
    log "    Total= $total"
fi
log "================================================================"
log ""