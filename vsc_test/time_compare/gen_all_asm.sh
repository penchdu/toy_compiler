#!/bin/bash
# gen_all_asm.sh - WSL: generate .s for case dir (no while loop inside test func)
# Run: ./gen_all_asm.sh [case_subdir] [case_filter] [tmp_name] [asm_out_dir]
#   case_subdir: subdirectory under time_compare/ (default "case")
#   case_filter: only process cases whose name contains this string (default "" = all)
#   tmp_name:    tmp dir name under case_subdir/ (default "gen_all_asm_tmp")
#   asm_out_dir: optional absolute dir to store generated .s, overrides tmp dir under case_subdir/

SCRIPT_DIR=$(cd $(dirname $BASH_SOURCE) && pwd)
ROOT_DIR=$(cd $SCRIPT_DIR/.. && pwd)
case_subdir=${1:-case}
case_filter=${2:-}
[[ $case_filter == ALL ]] && case_filter=     # special value ALL = no filter (process all cases)
# .c suffix (e.g. 22var2.c) = exact match a single case; no suffix = contains match
case_exact=0
if [[ $case_filter == *.c ]]; then
    case_filter=${case_filter%.c}
    case_exact=1
fi
tmp_name=${3:-gen_all_asm_tmp}
asm_out_dir=${4:-}          # optional: absolute dir for generated .s, overrides the default tmp dir under case_subdir
case_file_dir=$SCRIPT_DIR/$case_subdir

if [[ -n $asm_out_dir ]]; then
    TMP_DIR=$asm_out_dir
else
    TMP_DIR=$case_file_dir/$tmp_name
fi
[[ -f $TMP_DIR ]] && rm $TMP_DIR
mkdir -p $TMP_DIR

VSC=$ROOT_DIR/vsc/build/vsc
COUNT_DIR=$TMP_DIR/count
mkdir -p $COUNT_DIR

# SCHED_PRESSURE: 1 (default) = enable pressure-aware scheduling; 0 = disable (baseline for comparison)
SCHED_PRESSURE=${SCHED_PRESSURE:-1}
if [[ $SCHED_PRESSURE == 1 ]]; then
    GCC_SCHED_PRESSURE=-fsched-pressure
    CLANG_SCHED_PRESSURE="-mllvm -misched-regpressure"
else
    GCC_SCHED_PRESSURE=
    CLANG_SCHED_PRESSURE=
fi

ENABLE_DUMP=0

# gcc and system clang-20 compile options (unrelated to clang18, defined locally here)
GCC_CC=gcc
GCC_OPT_O0="-O0 -masm=intel -mno-red-zone -fno-asynchronous-unwind-tables"
GCC_OPT_O2="-O2 -masm=intel -mno-red-zone -fno-asynchronous-unwind-tables"
GCC_NO_IDENT=-fno-ident
SYSTEM_CLANG_O2="clang-20 -O2 -masm=intel -mno-red-zone -fno-asynchronous-unwind-tables -fno-PIC -fno-vectorize -fno-slp-vectorize -fno-omit-frame-pointer -fverbose-asm"

. $SCRIPT_DIR/clang18_env.sh
LLVM_CC=$CLANG_CC
env | grep '^clang18_.*=1$' | sed 's/^clang18_//; s/=1$//' | sort > $TMP_DIR/passes.txt

echo "=== Generating .s for ${case_subdir} ==="

VARIANT_FILE=$TMP_DIR/variants.txt
if [[ -f $VARIANT_FILE ]]; then
    VARIANTS=($(grep -v '^[[:space:]]*$' $VARIANT_FILE))
else
    VARIANTS=(gcc_O0 gcc_O2 clang_O2 clang18 vsc_O1)
fi

for case in $(ls -v $case_file_dir/*.c); do
    [[ ! -f $case ]] && continue
    stripped_case_name=$(basename $case .c)

    if [[ -n $case_filter ]]; then
        if (( case_exact )); then
            [[ $stripped_case_name != $case_filter ]] && continue
        else
            [[ $stripped_case_name != *$case_filter* ]] && continue
        fi
    fi

    out=$TMP_DIR/$stripped_case_name
    mkdir -p $out
    cp $case $out/

    marks=""
    for v in ${VARIANTS[@]}; do
        outfile=$out/${stripped_case_name}_${v}.s
        sf=$outfile
        need=0
        if [[ ! -f $sf || ! $sf -nt $case ]]; then
            need=1
        fi
        if [[ $v == vsc_O1 ]]; then
            if [[ -f $sf && ! $sf -nt $VSC ]]; then
                need=1
            fi
            score_cfg=$ROOT_DIR/vsc/score_config.txt
            if [[ -f $sf && -f $score_cfg && ! $sf -nt $score_cfg ]]; then
                need=1
            fi
        fi
        if (( ! need )); then
            if [[ $v == vsc_O1 ]]; then
                sed -i 's/^[[:space:]]*\.section[[:space:]]*".*note\.GNU-stack/#&/' $sf
            fi
            # .s is up-to-date but count file may be missing/empty (stale): only regenerate count, skip recompile
            if [[ $v == clang18 || $v == vsc_O1 ]]; then
                cnt_file=$COUNT_DIR/${stripped_case_name}_${v}.count
                if [[ ! -s $cnt_file ]]; then
                    if [[ $v == clang18 ]]; then
                        python3 $SCRIPT_DIR/count_asm.py $outfile llvm --count > $cnt_file
                    else
                        python3 $SCRIPT_DIR/count_asm.py $outfile vsc --count > $cnt_file
                    fi
                fi
            fi
            continue
        fi
        case $v in
            gcc_O0)
                $GCC_CC $GCC_OPT_O0 $GCC_NO_IDENT $GCC_SCHED_PRESSURE \
                    -S $case -o $outfile \
                    && marks+=" $v" || marks+=" -"
                if [[ -f $outfile ]]; then
                    insn=$(grep -cP '^\s+[a-z]' $outfile || echo 0)
                    echo $insn > $COUNT_DIR/${stripped_case_name}_${v}.insn
                fi
                ;;
            gcc_O2)
                $GCC_CC $GCC_OPT_O2 $GCC_NO_IDENT $GCC_SCHED_PRESSURE \
                    -S $case -o $outfile \
                    && marks+=" $v" || marks+=" -"
                ;;
            clang_O2)
                $SYSTEM_CLANG_O2 $CLANG_SCHED_PRESSURE \
                    -S $case -o $outfile 2>$out/clang_err.tmp \
                    && { rm -f $out/clang_err.tmp; marks+=" $v"; } \
                    || { >&2 cat $out/clang_err.tmp; rm -f $out/clang_err.tmp; marks+=" -"; }
                ;;
            clang18)
                $LLVM_CC $CLANG_FLAGS $CLANG_SCHED_PRESSURE \
                    -S $case -o $outfile && marks+=" $v" || marks+=" -"
                if [[ -f $outfile ]]; then
                    sed -i '/^[[:space:]]*\.ident/d
                            /^[[:space:]]*\.addrsig/d
                            /^[[:space:]]*\.section[[:space:]]*".*note\.GNU-stack/d' $outfile
                    python3 $SCRIPT_DIR/count_asm.py $outfile llvm --count > $COUNT_DIR/${stripped_case_name}_${v}.count
                    if [[ $ENABLE_DUMP == 1 ]]; then
                        $LLVM_CC -Xclang -ast-dump -fsyntax-only \
                            $case > $out/${stripped_case_name}_clang_ast.txt 2>&1
                        $LLVM_CC -emit-llvm -O0 -S \
                            $case -o $out/${stripped_case_name}_ir-O0.ll 2>&1
                        $LLVM_CC -emit-llvm -S $CLANG_FLAGS \
                            $case -o $out/${stripped_case_name}_ir-O2.ll 2>&1
                        $LLVM_CC $CLANG_FLAGS -c \
                            -mllvm -stop-after=finalize-isel \
                            $out/${stripped_case_name}_ir-O2.ll -o $out/${stripped_case_name}_mir-pre-ra.mir 2>&1
                        $LLVM_CC $CLANG_FLAGS -c \
                            -mllvm -stop-after=greedy \
                            $out/${stripped_case_name}_ir-O2.ll -o $out/${stripped_case_name}_mir-after-ra.mir 2>&1
                        $LLVM_CC $CLANG_FLAGS -c \
                            -mllvm -stop-after=virtregrewriter \
                            $out/${stripped_case_name}_ir-O2.ll -o $out/${stripped_case_name}_mir-after-rewriter.mir 2>&1
                        $LLVM_CC $CLANG_FLAGS -c \
                            -mllvm -stop-after=prologepilog \
                            $out/${stripped_case_name}_ir-O2.ll -o $out/${stripped_case_name}_mir-after-prologepilog.mir 2>&1
                        $LLVM_CC $CLANG_FLAGS -c \
                            -mllvm -stop-after=postrapseudos \
                            $out/${stripped_case_name}_ir-O2.ll -o $out/${stripped_case_name}_mir-after-postrapseudos.mir 2>&1
                        $LLVM_CC $CLANG_FLAGS -c \
                            -mllvm -stop-after=livedebugvalues \
                            $out/${stripped_case_name}_ir-O2.ll -o $out/${stripped_case_name}_mir-final.mir 2>&1
                    fi
                fi
                ;;
            vsc_O1)
                cp $ROOT_DIR/vsc/score_config.txt $out/score_config.txt
                vsc_err=$(cd $out && $VSC $case  >/dev/null)
                rm -f $out/a0.s
                if [[ -f $out/a1.s ]]; then
                    mv $out/a1.s $outfile && marks+=" $v"
                    sed -i 's/^[[:space:]]*\.section[[:space:]]*".*note\.GNU-stack/#&/' $outfile
                    python3 $SCRIPT_DIR/count_asm.py $outfile vsc --count > $COUNT_DIR/${stripped_case_name}_${v}.count
                else
                    marks+=" -"
                    >&2 printf "\n[ERR] vsc failed for %s:\n%s\n" $stripped_case_name "$vsc_err"
                fi
                ;;
        esac
    done
    if [[ -n $marks ]]; then
        printf "  %-15s%s\n" $stripped_case_name "$marks"
    fi
done

# Write default variants.txt only if caller didn't provide one.
if [[ ! -f $VARIANT_FILE ]]; then
    cat > $TMP_DIR/variants.txt << 'VARIANTS_EOF'
gcc_O0
gcc_O2
clang_O2
clang18
vsc_O1
VARIANTS_EOF
fi