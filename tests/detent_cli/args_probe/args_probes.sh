#!/bin/bash
# A1: each reader shape outside a program's table fails to compile, in its own block of
# args_probe.cc, and the control (SHAPE 0) compiles, runs and refuses an unknown word.
#   tests/detent_cli/args_probe/args_probes.sh CXX OUT_DIR
set -uo pipefail
cxx=${1:?CXX}
out=${2:?OUT_DIR}
here=$(cd "$(dirname "$0")" && pwd)
src=$here/args_probe.cc
root=$(cd "$here/../../.." && pwd)
mkdir -p "$out"
flags=(-std=c++20 -I "$root/src")
status=0
"$cxx" "${flags[@]}" -DSHAPE=0 -o "$out/control" "$src" "$root/src/detent_cli/args.cc" >"$out/control.log" 2>&1 ||
	{ echo "FAIL control: does not build ($cxx):"; sed 's/^/  | /' "$out/control.log" | head -20; exit 1; }
"$out/control" || status=1
names=("" "X1 a compared word" "X2 an index" "X3 a character matcher" "X4 a computed name" \
	"an entry made beside the table" "an entry copied out of the table" \
	"split() in a table with no positionals" "split()'s words compared" "split()'s words bound and indexed" \
	"a forwarded argv compared whole" "argv[0] through the host" \
	"a table the program's table does not list (as<Spy>)" "an entry spelled at run time" \
	"an explicit specialization of Args, reading a forwarded argv")
for shape in 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do
	# Each block of the shape: its #if/#elif line to the next #elif, #else or #endif.
	blocks=$(awk -v shape="SHAPE == $shape " 'index($0, shape) && /^#(el)?if/ { from = NR; next }
		from && /^#(elif|else|endif)/ { print from "-" NR; from = 0 }
		' "$src")
	log=$out/shape$shape.log
	if "$cxx" "${flags[@]}" -DSHAPE=$shape -fsyntax-only "$src" >"$log" 2>&1; then
		echo "FAIL ${names[$shape]}: compiles ($cxx)"
		status=1
		continue
	fi
	error=$(grep -m1 -E ':[0-9]+:[0-9]+: error' "$log")
	line=$(sed -nE 's/.*args_probe\.cc:([0-9]+):[0-9]+: error.*/\1/p' <<<"$error")
	inside=
	for block in $blocks; do
		[ -n "$line" ] && [ "$line" -gt "${block%-*}" ] && [ "$line" -lt "${block#*-}" ] && inside=1
	done
	if [ -z "$inside" ]; then
		echo "FAIL ${names[$shape]}: the first error is outside its blocks (${blocks//$'\n'/ }): $error"
		status=1
		continue
	fi
	echo "PASS ${names[$shape]}: does not compile ($cxx): ${error##*error: }"
done
exit $status
