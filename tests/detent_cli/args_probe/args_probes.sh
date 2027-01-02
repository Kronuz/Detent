#!/bin/bash
# A1: each reader shape outside a program's table fails to compile, in its own block of
# args_probe.cc, and the control (SHAPE 0) compiles, runs through detent_cli::start and refuses an
# unknown word past the program's own catch: start prints `probe: unknown argument: --bogus` and
# exits the table's refusal status, 9; a program's own main does not link beside detent_cli's; and
# detent_cli's main holds no text of its image, so an image's macro reads no word of main's (D25);
# and the probe image carries the census of its table, whole, through an optimizing, dropping link
# and strip.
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
"$cxx" "${flags[@]}" -DSHAPE=0 -o "$out/control" "$src" "$root/src/detent_cli/args.cc" "$root/src/detent_cli/host.cc" \
	"$root/src/detent_cli/testing.cc" >"$out/control.log" 2>&1 ||
	{ echo "FAIL control: does not build ($cxx):"; sed 's/^/  | /' "$out/control.log" | head -20; exit 1; }
"$out/control" 2>"$out/control.err"
code=$?
if [ "$code" != 9 ] || [ "$(cat "$out/control.err")" != "probe: unknown argument: --bogus" ]; then
	echo "FAIL control: exit $code, stderr: $(cat "$out/control.err")"
	status=1
else
	echo "PASS control: start printed the refusal ($(cat "$out/control.err")) and exited 9"
fi
# detent_cli's main object, compiled as the build compiles it, apart from every image, and given
# here every definition an image could lend it: the probe's own and the three names round 4's main
# read, so a main that includes its image again builds here and is caught by what it does.
main_flags=(-DSHAPE=0 -DARGS_PROBE_ARGV_MACRO -DDETENT_IMAGE_SOURCE="\"$src\"" -DDETENT_IMAGE= -DDETENT_IMAGE_TABLE=Probe)
"$cxx" "${flags[@]}" "${main_flags[@]}" -c -o "$out/main.o" "$root/src/detent_cli/main.cc" >"$out/main.log" 2>&1 ||
	{ echo "FAIL detent_cli's main: does not build apart from an image ($cxx):"; sed 's/^/  | /' "$out/main.log" | head -20; exit 1; }
# p1b's main half: a program's own main beside detent_cli's main object is a duplicate symbol.
if "$cxx" "${flags[@]}" -DSHAPE=0 -o "$out/two-mains" "$src" "$out/main.o" "$root/src/detent_cli/args.cc" \
	"$root/src/detent_cli/host.cc" "$root/src/detent_cli/testing.cc" >"$out/two-mains.log" 2>&1; then
	echo "FAIL a program's own main beside detent_cli's: links ($cxx)"
	status=1
elif grep -qE "duplicate symbol '?_main'?|multiple definition of .main'" "$out/two-mains.log"; then
	echo "PASS a program's own main beside detent_cli's: does not link ($cxx): $(grep -m1 -E "duplicate symbol|multiple definition" "$out/two-mains.log")"
else
	echo "FAIL a program's own main beside detent_cli's: the link fails on no duplicate main: $(grep -m1 error "$out/two-mains.log")"
	status=1
fi
# D25, by the text: every file main's object is compiled from, the toolchain's aside, is detent_cli's.
sources=$("$cxx" "${flags[@]}" "${main_flags[@]}" -MM "$root/src/detent_cli/main.cc" 2>"$out/main-sources.log" |
	tr -d '\\' | tr -s ' \n' '\n\n' | sed '1d;/^$/d' | while read -r file; do (cd "$(dirname "$file")" && echo "$(pwd -P)/$(basename "$file")"); done)
outside=$(grep -vE "^$(cd "$root/src/detent_cli" && pwd -P)/[a-z_]+\.(cc|hh)$" <<<"$sources" | tr '\n' ' ')
if [ -z "$sources" ] || [ -n "$outside" ]; then
	echo "FAIL detent_cli's main holds its image's text ($cxx): ${outside:-no source listed: $(head -1 "$out/main-sources.log")}"
	status=1
else
	echo "PASS detent_cli's main holds no text but detent_cli's ($cxx): $(sed 's|.*/||' <<<"$sources" | sort | tr '\n' ' ')"
fi
# D25, by the run: the probe image's macro over `Argv(argc, argv)` prints no word of main's, and the
# words reach the image's table alone, whose start refuses the first.
if ! "$cxx" "${flags[@]}" -DSHAPE=0 -DARGS_PROBE_ARGV_MACRO -o "$out/macro" "$src" "$out/main.o" "$root/src/detent_cli/args.cc" \
	"$root/src/detent_cli/host.cc" "$root/src/detent_cli/testing.cc" >"$out/macro.log" 2>&1; then
	echo "FAIL an image's macro over main's Argv: the image does not link with detent_cli's main ($cxx): $(grep -m1 -E "error|Undefined|undefined" "$out/macro.log")"
	status=1
else
	"$out/macro" secret-1 secret-2 >"$out/macro.out" 2>"$out/macro.err"
	code=$?
	if [ -s "$out/macro.out" ]; then
		echo "FAIL an image's macro over main's Argv: main's words reached the image's text ($cxx): $(tr '\n' ' ' <"$out/macro.out")"
		status=1
	elif [ "$code" != 9 ] || [ "$(cat "$out/macro.err")" != "probe: unknown argument: secret-1" ]; then
		echo "FAIL an image's macro over main's Argv: exit $code, stderr: $(cat "$out/macro.err")"
		status=1
	else
		echo "PASS an image's macro over main's Argv: no word captured; the table refused the first ($(cat "$out/macro.err")), exit 9 ($cxx)"
	fi
fi
# The census the probe image carries (census.hh: start<Probe> leaves it), by value: Probe's closure over
# its hands_to, in the image as linked, optimized, linked to drop what nothing references, and each
# stripped. detent_cli's main object starts no table and carries none, which the reader refuses.
python=${PYTHON:-python3}
reader=$root/tests/release/compat/census_read.py
expected="env ARGS_PROBE_HOME
env HOME
env XDG_CONFIG_HOME
env XDG_RUNTIME_DIR
env XDG_STATE_HOME
flag --color
flag --color=
flag --config
flag --log-level
flag --log-level=
flag --no-color
flag --system
flag --verbosity
flag --verbosity=
flag -v
flag -vv
flag -vvv
positional NAME
removed-env ARGS_PROBE_WORKERS
removed-flag --workers
table probe"
case $(uname -s) in
Darwin) drop="-Wl,-dead_strip" ;;
*) drop="-ffunction-sections -fdata-sections -Wl,--gc-sections" ;;
esac
census_of() { # NAME IMAGE: IMAGE's census is EXPECTED, from one record
	local lines held
	lines=$("$python" -I "$reader" lines "$2" 2>&1)
	held=$("$python" -I "$reader" sections "$2" 2>&1 | tr '\n' ' ')
	if [ "$lines" = "$expected" ] && [[ $held == *", 1 records "* ]]; then
		echo "PASS the census of $1 is its table's ($cxx): $(wc -l <<<"$lines" | tr -d ' ') lines; $held"
	else
		echo "FAIL the census of $1 ($cxx): $held: $(diff <(echo "$expected") <(echo "$lines") | grep '^[<>]' | tr '\n' ' ')"
		status=1
	fi
}
[ ! -x "$out/macro" ] || census_of "the probe image" "$out/macro"
for variant in "optimized:-O2" "optimized and dropped:-O2 $drop"; do
	image=$out/census-$(tr -c 'a-z\n' '-' <<<"${variant%%:*}")
	# shellcheck disable=SC2086
	if ! "$cxx" "${flags[@]}" -DSHAPE=0 -DARGS_PROBE_ARGV_MACRO ${variant#*:} -o "$image" "$src" "$out/main.o" \
		"$root/src/detent_cli/args.cc" "$root/src/detent_cli/host.cc" "$root/src/detent_cli/testing.cc" >"$image.log" 2>&1; then
		echo "FAIL the census of the probe image, ${variant%%:*}: does not build ($cxx): $(grep -m1 -E "error|Undefined|undefined" "$image.log")"
		status=1
		continue
	fi
	census_of "the probe image, ${variant%%:*}" "$image"
	if strip -o "$image.stripped" "$image" 2>"$image.strip.log"; then
		census_of "the probe image, ${variant%%:*} and stripped" "$image.stripped"
	else
		echo "FAIL the census of the probe image, ${variant%%:*} and stripped: strip fails: $(head -1 "$image.strip.log")"
		status=1
	fi
done
none=$("$python" -I "$reader" lines "$out/main.o" 2>&1)
if [ $? = 1 ] && [ "$none" = "FAIL census: $out/main.o: no census section" ]; then
	echo "PASS detent_cli's main object carries no census, which the reader refuses ($cxx): $none"
else
	echo "FAIL detent_cli's main object: the reader answered: $none"
	status=1
fi
names=("" "X1 a compared word" "X2 an index" "X3 a character matcher" "X4 a computed name" \
	"an entry made beside the table" "an entry copied out of the table" \
	"split() in a table with no positionals" "split()'s words compared" "split()'s words bound and indexed" \
	"a forwarded argv compared whole" "argv[0] through the host" \
	"a table the program's table does not list (as<Spy>)" "an entry spelled at run time" \
	"an explicit specialization of Args, reading a forwarded argv" "an entry in no list, read before check" \
	"a member-template entry spelled at the call site" "a member-template character matcher" \
	"a flag entry read as a positional" "another program's variable" "a hands_to that is no Tables<...>" \
	"an Argv made outside detent_cli's main" "a refusal's text read by the program" \
	"an Args made from words outside start" "take_logging under a table that names no LoggingInputs" \
	"the logging words by a computed key" "a variable entry read as a flag" \
	"a location variable by index, through ConfigInputs" "a table's own location variable named by #" \
	"a table's own location variable with a NUL after it" "a program's table that lists no ConfigInputs" \
	"the word after a refused flag" "a refused variable's value" "a value entry among the variables" \
	"a variable named HOME=" "a variable named XDG_STATE_HOME= by #" "a variable's name with a dot" \
	"a variable's name with a digit first" "given() of an entry that is not refused" \
	"a variable named HOME= in a table never read" "a location variable as written, among the variables" \
	"the process's words read by the program" "a value entry among the commands")
# The rule each of shapes 31-40 and 42 breaks, as its log names it: a token's refusal text (args.hh) or the
# lists' rule, ListedTable.
rules=()
rules[31]="no mode or value entry"
rules[32]="no variable entry"
rules[38]="an entry that is not refused"
for shape in 33 34 35 36 37 39 40 42; do rules[$shape]="ListedTable"; done
for shape in $(seq 1 42); do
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
	rule=${rules[$shape]:-}
	if [ -n "$rule" ] && ! grep -qF -- "$rule" "$log"; then
		echo "FAIL ${names[$shape]}: its log does not name its rule ($rule): $error"
		status=1
		continue
	fi
	echo "PASS ${names[$shape]}: does not compile ($cxx): ${error##*error: }${rule:+ [$rule]}"
done
exit $status
