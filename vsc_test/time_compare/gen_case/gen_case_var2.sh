#!/bin/bash
# usage: bash gen_var2_max.sh N > reg_Nvar2.c
# N = total vars (includes n and loop counter)
# Maximizes variables per statement: all data vars + n on RHS

# ===== operator config: comment out an op to disable it =====
DIR=$(cd $(dirname $BASH_SOURCE) && pwd)

OPS=('*' + -)
NUM_OPS=${#OPS[@]}

n=$1
DATA=$((n - 2))

cat <<EOF
int test(int n)
{
EOF
for i in $(seq 0 $((DATA-1))); do
    echo "	int v$i = $((i+1));"
done
cat <<EOF

	int i0 = n * $(( 30000000 / (DATA * DATA / 10 + 1) ));
	while ((i0 = i0 - 1) > 0)
	{
EOF

for i in $(seq 0 $((DATA-1))); do
    if [[ $DATA -ge 5 ]]; then
        a=$(( (i+1) % DATA ))
        b=$(( (i+2) % DATA ))
        c=$(( (i+3) % DATA ))
        d=$(( (i+5) % DATA ))
        op1=${OPS[$(( RANDOM % NUM_OPS ))]}
        op2=${OPS[$(( RANDOM % NUM_OPS ))]}
        line="v$i = v$a $op1 v$b + v$c $op2 v$d"
    else
        a=$(( (i+1) % DATA ))
        b=$(( (i+2) % DATA ))
        op1=${OPS[$(( RANDOM % NUM_OPS ))]}
        line="v$i = v$a $op1 v$b"
        c=-1
        d=-1
    fi

    terms=()
    for j in $(seq 0 $((DATA-1))); do
        if [[ $j -ne $i && $j -ne $a && $j -ne $b && $j -ne $c && $j -ne $d ]]; then
            terms+=(v$j)
        fi
    done
    terms+=(n)

    T=${#terms[@]}
    for k in $(seq $((T-1)) -1 1); do
        r=$(( RANDOM % (k+1) ))
        tmp=${terms[$k]}
        terms[$k]=${terms[$r]}
        terms[$r]=$tmp
    done

    for k in $(seq 0 $((T-1))); do
        op=${OPS[$(( RANDOM % NUM_OPS ))]}
        line="$line $op ${terms[$k]}"
    done

    echo "		$line;"
done

echo "	}"
echo -n "	return v0"
for i in $(seq 1 $((DATA-1))); do
    echo -n " + v$i"
done
echo ";"
echo "}"