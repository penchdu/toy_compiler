#!/bin/bash
# Generate all cases into case1/
cd $(dirname $BASH_SOURCE)
mkdir -p case1

for n in $(seq 2 37); do
    bash gen_case.sh $n var
    bash gen_case.sh $n var_1
    bash gen_case.sh $n var2
    bash gen_case.sh $n var4
done

cp gen_case_tmp/*var_a.c case1/
cp gen_case_tmp/*var_a.1.c case1/
cp gen_case_tmp/*var_asm.c case1/
cp gen_case_tmp/*var_asmd.c case1/

echo "=== done ==="
ls case1/ | wc -l
ls -v case1/