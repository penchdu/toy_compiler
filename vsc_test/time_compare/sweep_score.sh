#!/bin/bash
# sweep_score.sh — sweep a single scoring parameter (SWEEP_KEY) in score_config.txt:
#   each combo does two things: 1. modify score_config.txt  2. run asm_compare.sh
#   then read the diff value from the generated result file, sort by diff ascending and save to result/.
#
# Design: each run creates an isolated temp dir under /home/x (WSL native ext4),
#   copy the vsc executable + score_config.txt + dependent scripts + case sources there,
#   all compile/compare/intermediate artifacts stay in that temp dir (avoid frequent cross-OS reads/writes + unreliable mtime),
#   finally copy the result file back to the original result dir and clean up the temp dir.

SCRIPT_DIR=$(cd $(dirname $BASH_SOURCE) && pwd)
ROOT_DIR=$(cd $SCRIPT_DIR/.. && pwd)

RATE_START=${1:-1}
RATE_END=${2:-100}
RATE_STEP=${3:-1}

# score_config.txt parameter name to sweep (change only this line to sweep a different parameter)
SWEEP_KEY=schedu_score_s1s2_rate

# ---------- source file locations (Windows shared drive) ----------
SRC_VSC=$ROOT_DIR/vsc/build/vsc
SRC_CFG=$ROOT_DIR/vsc/score_config.txt
CASE_SUBDIR=case_outer_loop2
SRC_CASE_DIR=$SCRIPT_DIR/$CASE_SUBDIR
SRC_RESULT_DIR=$SRC_CASE_DIR/result

# ---------- create isolated temp dir under /home/x and copy dependencies ----------
WORK=/home/x/sweep_$(date +%Y%m%d_%H%M%S)_$$
W_SCRIPT_DIR=$WORK/vsc_test/time_compare
W_CASE_DIR=$W_SCRIPT_DIR/$CASE_SUBDIR
W_CFG=$WORK/vsc_test/vsc/score_config.txt
W_RESULT_DIR=$W_CASE_DIR/result
TMPDIR=$WORK/sweep_tmp

cleanup() { rm -rf $WORK; }
trap cleanup EXIT

mkdir -p $WORK/vsc_test/vsc/build $W_SCRIPT_DIR $W_CASE_DIR
cp $SRC_VSC $WORK/vsc_test/vsc/build/vsc   || { echo "[ERR] copy vsc failed" >&2; exit 1; }
cp $SRC_CFG $W_CFG                        || { echo "[ERR] copy score_config.txt failed" >&2; exit 1; }
cp $SCRIPT_DIR/asm_compare.sh $W_SCRIPT_DIR/ || { echo "[ERR] copy asm_compare.sh failed" >&2; exit 1; }
cp $SCRIPT_DIR/gen_all_asm.sh $W_SCRIPT_DIR/ || { echo "[ERR] copy gen_all_asm.sh failed" >&2; exit 1; }
cp $SCRIPT_DIR/clang18_env.sh   $W_SCRIPT_DIR/   || { echo "[ERR] copy clang18_env.sh failed" >&2; exit 1; }
cp $SCRIPT_DIR/count_asm.py $W_SCRIPT_DIR/   || { echo "[ERR] copy count_asm.py failed" >&2; exit 1; }
cp $SRC_CASE_DIR/*.c        $W_CASE_DIR/     || { echo "[ERR] copy cases failed" >&2; exit 1; }
mkdir -p $TMPDIR

STATIC_CFG=$(grep -vE "^[[:space:]]*${SWEEP_KEY}[[:space:]]*=" $W_CFG)

rate_vals=$(awk -v s=$RATE_START -v e=$RATE_END -v st=$RATE_STEP 'BEGIN{for(x=s;x<=e+st/2;x+=st)printf "%d\n",x}')

nrate=$(printf '%s\n' $rate_vals | sed '/^$/d' | wc -l)
TOTAL=$nrate

RAW=$TMPDIR/raw.txt
RUNLOG=$TMPDIR/runlog.txt
: > $RAW
: > $RUNLOG

echo "[info] work dir: $WORK" >&2
echo "[info] total $TOTAL combos ($SWEEP_KEY)" >&2

SEQ=0
for ssr in $rate_vals; do
    SEQ=$((SEQ+1))
    # 1 modify the config in the temp dir
    { printf '%s\n' "$STATIC_CFG"; printf '%s=%s\n' $SWEEP_KEY $ssr; } > $W_CFG
    # 2 run asm_compare.sh in the temp dir (record time before, then find only newer files after)
    touch $TMPDIR/ref
    $W_SCRIPT_DIR/asm_compare.sh "" $CASE_SUBDIR >/dev/null || exit 1
    rfile=$(find $W_RESULT_DIR -maxdepth 1 -name 'asm_compare_*.txt' -newer $TMPDIR/ref | head -n1)
    [[ -n $rfile ]] || { echo "[ERR] asm_compare.sh did not generate a result file" >&2; exit 1; }
    d=$(grep -E '^[[:space:]]*diff ' $rfile | awk '{print $NF}')
    mv $rfile $TMPDIR/
    printf '%-8s %8s\n' $ssr $d >> $RAW
    line=$(printf '[%d/%d] %s=%s diff=%s' $SEQ $TOTAL $SWEEP_KEY $ssr $d)
    printf '%s\n' "$line" >> $RUNLOG
    printf '%s\n' "$line" >&2
done

# ---------- generate summary and copy back to the original result dir ----------
mkdir -p $W_RESULT_DIR
SUMMARY=$W_RESULT_DIR/sweep_result_$(date +%Y%m%d_%H%M%S).txt
{
    echo "=== execution order ($SWEEP_KEY) ==="
    cat $RUNLOG
    echo ""
    echo "=== sorted by diff ascending ==="
    sort -k2 -n $RAW
} | tee $SUMMARY

mkdir -p $SRC_RESULT_DIR
cp $SUMMARY $SRC_RESULT_DIR/ || { echo "[ERR] failed to copy result file" >&2; exit 1; }
echo "[done] result copied to: $SRC_RESULT_DIR/$(basename $SUMMARY)" >&2