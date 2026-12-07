#!/bin/bash
# Selftest of A4's verdict in `reader_bench_ab.sh find`, on fake table_find_bench binaries (scripts
# printing JSON) with known outcomes. Prints "selftest passed"; exits 1 on the first wrong exit.
#   W present equal, absent 1.15x           exit 0
#   A absent 1.25x on every shape           exit 1
#   P present +10 ns over a ~1 ns floor     exit 1
#   V the head prints no paged rows         exit 1, names every paged cell
#   S the head lacks paged/random-40        exit 1, names it
#   B main lacks decoded/prefix-16          exit 1, names it
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$here/../.scratch"
work=$(mktemp -d "$here/../.scratch/ab-selftest.XXXXXX")
trap 'rm -rf "$work"' EXIT
shapes="prefix-16 prefix-40 prefix-255 random-4 random-8 random-16 random-40"
# fake OUT CODE KINDS PRESENT ABSENT [SKIP]: a bench printing KINDS rows for every shape but SKIP,
# PRESENT/ABSENT ns plus a jitter of 0-2 from a call counter.
fake() {
	local out=$1 code=$2 kinds=$3 present=$4 absent=$5 skip=${6:-}
	mkdir -p "$out/$code"
	cat > "$out/$code/table_find_bench" <<SH
#!/bin/bash
n=\$(cat "$out/$code/count" 2>/dev/null || echo 0); echo \$((n + 1)) > "$out/$code/count"
j=\$((n % 3))
for shape in $shapes; do
  for kind in $kinds; do
    [ "\$kind/\$shape" = "$skip" ] && continue
    echo "{\"case\": \"\$kind/\$shape\", \"present_ns\": \$(($present + j)).0, \"absent_ns\": \$(($absent + j)).0}"
  done
done
SH
	chmod +x "$out/$code/table_find_bench"
}
status=0
# check LABEL EXPECTED_EXIT MUST_NAME HEAD_KINDS PRESENT ABSENT [HEAD_SKIP [BASE_SKIP]]
check() {
	local label=$1 want=$2 named=$3 out=$work/$1
	fake "$out" base decoded 100 100 "${8:-}"
	fake "$out" head "$4" "$5" "$6" "${7:-}"
	bash "$here/reader_bench_ab.sh" find "$out" 10 > "$out/log" 2>&1
	local rc=$?
	if [ "$rc" != "$want" ] || { [ -n "$named" ] && ! grep -q "^A4 NOT within:.*$named" "$out/log"; }; then
		echo "selftest $label: exit $rc (want $want, naming '$named')" >&2
		grep '^A4 ' "$out/log" >&2
		status=1
	fi
}
check W 0 "" "decoded paged" 100 115
check A 1 "paged/random-4 absent" "decoded paged" 100 125
check P 1 "paged/prefix-16 present" "decoded paged" 110 100
check V 1 "paged/prefix-16 present missing from head" "decoded" 100 100
check S 1 "paged/random-40 absent missing from head" "decoded paged" 100 100 paged/random-40
check B 1 "decoded/prefix-16 present missing from base" "decoded paged" 100 100 "" decoded/prefix-16
[ "$status" = 0 ] && echo "selftest passed"
exit "$status"
