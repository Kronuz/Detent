#!/bin/bash
# No behavior change (operator-input-doors A5): BASE's shipped binaries and dumper, built from BASE's
# own tree, against the checkout's, on the same argument vectors and environments
# (differential_vectors.txt, rc5-operator-values correctness r3's): each run's exit code, stdout and
# stderr, and for detent get's agent start what a stand-in sibling records (its $0, arguments and
# DETENT_*, PATH, HOME, XDG_*, TMPDIR variables; it exits 3, so nothing waits for it). No vector starts a
# daemon; auth-none's service meets its default port held by the harness and ends at bind. Then both dumpers' process.* lines on agent, authority and relay files and environments.
# Paths are normalized. Exit 1 on any difference or a vacuous part, 125 on a setup error.
#   campaign job submit --quest operator-input-doors --ref BASE=<home>@<merge base> -- bash tests/release/compat/differential.sh
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
src=${JOB_SRC:-$PWD}
out=${JOB_OUT:-$src/.scratch/differential-out}
mkdir -p "$out"
cd "$src" || exit 125
main=${JOB_REF_BASE:-}
[ -n "$main" ] || { echo "SETUP: no --ref BASE"; exit 125; }
B=${DIFFERENTIAL_BUILD:-.scratch/build-differential}
BM=$PWD/.scratch/build-differential-base
git diff --quiet || { echo "SETUP: the checkout is not clean"; git status --short; exit 125; }
echo "head $(git rev-parse HEAD), main $(git -C "$main" rev-parse HEAD)"
flags=(-DCMAKE_BUILD_TYPE=RelWithDebInfo "-DCMAKE_C_FLAGS_RELWITHDEBINFO=-O2 -g" "-DCMAKE_CXX_FLAGS_RELWITHDEBINFO=-O2 -g"
	-DCMAKE_CXX_COMPILER=/usr/bin/clang++ -DCMAKE_C_COMPILER=/usr/bin/clang -DCMAKE_OSX_SYSROOT=
	-DDETENT_BUILD_MANAGED_AGENT=ON -DDETENT_BUILD_AUTHORITY=ON -DDETENT_BUILD_RELAY=ON -DDETENT_BUILD_BENCHMARKS=OFF
	-DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_TESTS=ON)
targets=(detent-reader detent-agent detent-authority detent-relay release_config_dump)
cmake -S . -B "$B" "${flags[@]}" >"$out/configure-head.log" 2>&1 || { echo "SETUP: head configure"; tail -30 "$out/configure-head.log"; exit 125; }
cmake --build "$B" -j4 --target "${targets[@]}" >"$out/build-head.log" 2>&1 || { echo "SETUP: head build"; tail -40 "$out/build-head.log"; exit 125; }
deps=()
for d in "$B"/_deps/*-src; do
	n=$(basename "$d" -src | tr '[:lower:]' '[:upper:]')
	deps+=("-DFETCHCONTENT_SOURCE_DIR_$n=$(cd "$d" && pwd)")
done
cmake -S "$main" -B "$BM" "${flags[@]}" "${deps[@]}" >"$out/configure-main.log" 2>&1 || { echo "SETUP: main configure"; tail -30 "$out/configure-main.log"; exit 125; }
cmake --build "$BM" -j4 --target "${targets[@]}" >"$out/build-main.log" 2>&1 || { echo "SETUP: main build"; tail -40 "$out/build-main.log"; exit 125; }
bin() { find "$(cd "$1" && pwd)" -maxdepth 2 -type f -name "$2" -perm -u+x | head -n 1; }

R=$out/r
rm -rf "$R"
mkdir -p "$R"
R=$(cd "$R" && pwd -P)
mkdir -m 0700 -p "$R/home" "$R/xdg/detent" "$R/dumproot"
for side in m h; do
	build=$B
	[ "$side" = m ] && build=$BM
	mkdir -p "$R/side-$side" "$R/launch-$side" "$R/only-$side"
	for b in detent detent-agent detent-authority detent-relay release_config_dump; do
		f=$(bin "$build" "$b")
		[ -n "$f" ] && [ -x "$f" ] || { echo "SETUP: $side has no $b"; exit 125; }
		cp "$f" "$R/side-$side/$b"
	done
	cp "$R/side-$side/detent" "$R/launch-$side/detent"
	cp "$R/side-$side/detent" "$R/only-$side/detent"
	cat >"$R/launch-$side/detent-agent" <<'EOF'
#!/bin/sh
# detent get's agent stand-in: records how it was started, then fails, so get does not wait.
{
	printf 'started=%s\n' "$0"
	for arg in "$@"; do printf 'arg=%s\n' "$arg"; done
	/usr/bin/env | /usr/bin/grep -E '^(DETENT_|PATH=|HOME=|XDG_|TMPDIR=)' | LC_ALL=C /usr/bin/sort
} >"$RECORD"
exit 3
EOF
	chmod 0755 "$R/launch-$side/detent-agent"
done
private() { printf '%s\n' "$2" >"$R/$1"; chmod 0600 "$R/$1"; }
private bad.json '{'
private unknown.json '{"frobnicate": 1}'
private auth-port.json '{"port": 1}'
private relay-port.json "{\"address\": \"127.0.0.1\", \"port\": 1, \"ca\": \"$R/absent-ca.pem\"}"
private relay-noca.json '{"address": "127.0.0.1", "port": 1}'
private agent-plain.json '{}'
private agent-managed.json "{\"managed_path\": \"$R/m.json\"}"
private agent-process.json '{"managed_path": "m.json", "generation_dir": "g", "runtime_dir": "rt", "shutdown_timeout_ms": 11, "publisher_user": "4242"}'
private agent-gen.json "{\"managed_path\": \"$R/m.json\", \"generation_dir\": \"$R/g2\"}"
private get.json "{\"managed_path\": \"$R/m.json\", \"generation_dir\": \"$R/gen\", \"runtime_dir\": \"$R/rd\"}"
private auth-process.json '{"port": 1, "reactors": 3, "runtime_dir": "rt", "max_clients": 77, "max_in_flight": 5, "idle_timeout_ms": 9, "shutdown_timeout_ms": 11, "upstream_ca": "ca.pem", "log_level": "debug", "color": "never"}'
private auth-empty.json '{}'
private relay-process.json '{"max_clients": 77, "max_in_flight": 5, "idle_timeout_ms": 9, "shutdown_timeout_ms": 11, "runtime_dir": "rt", "log_level": "debug"}'
private relay-empty.json '{}'
printf '{}\n' >"$R/open.json"
chmod 0644 "$R/open.json"
for f in detent-authority.json detent-relay.json detent-agent.json; do
	printf '{"frobnicate": 1}\n' >"$R/xdg/detent/$f"
	chmod 0600 "$R/xdg/detent/$f"
done
uid=$(id -u)
norm() {
	sed -e "s#$R/launch-[mh]#@L@#g" -e "s#$R/only-[mh]#@O@#g" -e "s#$R/side-[mh]#@D@#g" -e "s#$R/dumproot##g" \
		-e "s#$R#@R@#g" -e "s#launch-[mh]/#@RL@/#g" -e "s/detent-$uid\$/detent-UID/" -e "s/detent-$uid\([^0-9]\)/detent-UID\1/g" \
		-e "s/detent-60123\$/detent-UID/" -e "s/detent-60123\([^0-9]\)/detent-UID\1/g" \
		-e 's/[0-9]\{4\}-[0-9]\{2\}-[0-9]\{2\} [0-9]\{2\}:[0-9]\{2\}:[0-9]\{2\}\.[0-9]\{3\}/@T@/g' \
		-e 's/founded authority [0-9a-f]\{32\}/founded authority @ID@/g'
}
sub() { # WORD SIDE: the word with the side's directories
	local w=$1 side=$2
	w=${w//@RL@/launch-$side}
	w=${w//@L@/$R/launch-$side}
	w=${w//@O@/$R/only-$side}
	w=${w//@D@/$R/side-$side}
	w=${w//@R@/$R}
	printf '%s' "$w"
}
compose() { # SIDE WORD...: envlist, the base with each word applied (unset:VAR removes VAR)
	local side=$1 w v e kept
	shift
	envlist=("${base[@]}")
	for w in "$@"; do
		v=$(sub "$w" "$side")
		if [[ $v == unset:* ]]; then
			kept=()
			for e in "${envlist[@]}"; do [[ $e == "${v#unset:}="* ]] || kept+=("$e"); done
			envlist=("${kept[@]}")
		else
			envlist+=("$v")
		fi
	done
}
fresh() { # the per-run directories, empty
	rm -rf "$R/run" "$R/state" "$R/rt" "$R/rd" "$R/gen" "$R/g" "$R/g1" "$R/g2" "$R/t1" "$R/t2" "$R/t3" "$R/s1" \
		"$R/home/Library" "$R/home/.config" "$R/home/.local" "$R/record"
	mkdir -m 0700 "$R/run" "$R/state" "$R/gen" "$R/t1" "$R/t2" "$R/t3"
}
# The authority's default port (127.0.0.1:8317) held for section A, so auth-none ends at bind on every
# host; held already by another process, it is busy either way.
/usr/bin/perl -MIO::Socket::INET -e 'IO::Socket::INET->new(LocalAddr => "127.0.0.1", LocalPort => 8317,
	Listen => 1) or exit 0; sleep 3600' </dev/null >/dev/null 2>&1 &
holder=$!
trap 'kill "$holder" 2>/dev/null' EXIT
for _ in $(seq 50); do
	/usr/bin/perl -MIO::Socket::INET -e 'exit !IO::Socket::INET->new(PeerAddr => "127.0.0.1:8317")' && break
	sleep 0.1
done
/usr/bin/perl -MIO::Socket::INET -e 'exit !IO::Socket::INET->new(PeerAddr => "127.0.0.1:8317")' ||
	{ echo "SETUP: 127.0.0.1:8317 is not held"; exit 125; }
status=0 same=0 total=0 launched=0
: >"$out/head-runs.txt"
echo "== A. the shipped binaries, main's against the head's"
base=("PATH=/usr/bin:/bin" "HOME=$R/home" "XDG_RUNTIME_DIR=$R/run" "XDG_STATE_HOME=$R/state" "TZ=UTC0" "RECORD=$R/record")
while IFS='|' read -r id envs cmd; do
	case $id in '' | '#'*) continue ;; esac
	for side in m h; do
		# shellcheck disable=SC2086 # one word per environment entry
		compose "$side" $envs
		a=()
		for w in $cmd; do a+=("$(sub "$w" "$side")"); done
		fresh
		(cd "$R" && env -i "${envlist[@]}" /usr/bin/perl -e 'alarm 30; exec { $ARGV[0] } @ARGV or die "exec $ARGV[0]: $!\n"' \
			"${a[@]}") >"$R/out" 2>"$R/err" </dev/null
		x=$?
		{
			echo "exit $x"
			sed 's/^/out: /' "$R/out"
			sed 's/^/err: /' "$R/err"
			[ ! -f "$R/record" ] || sed 's/^/rec: /' "$R/record"
		} | norm >"$R/$id.$side"
	done
	total=$((total + 1))
	grep -q '^rec: started=' "$R/$id.h" && launched=$((launched + 1))
	if cmp -s "$R/$id.m" "$R/$id.h"; then
		same=$((same + 1))
	else
		echo "DIFFERENT $id ($envs | $cmd): main's -, the head's +"
		diff -u "$R/$id.m" "$R/$id.h" | sed 1,2d
		status=1
	fi
	{ echo "### $id | $envs | $cmd"; cat "$R/$id.h"; } >>"$out/head-runs.txt"
done <"$here/differential_vectors.txt"
accepted=$(grep -c '^exit 0$' "$out/head-runs.txt")
refused=$(grep -c '^exit [1-9]' "$out/head-runs.txt")
echo "A: $same of $total vectors identical; $accepted exit 0, $refused exit nonzero, $launched started the stand-in"
[ "$launched" -ge 12 ] && [ "$total" -ge 150 ] || { echo "A: VACUOUS ($total vectors, $launched starts)"; status=1; }

echo "== B. the dumpers' process lines: the parse functions on files and environments behavior.sh B did not run"
base=("PATH=/usr/bin:/bin" "HOME=$R/home" "XDG_RUNTIME_DIR=$R/run" "XDG_STATE_HOME=$R/state" "TZ=UTC0"
	"RELEASE_DUMP_ROOT=$R/dumproot" "RELEASE_DUMP_ARGV0=detent-agent")
keys='^process\.(log_level|color|color_depth|runtime_dir|port|reactors|max_clients|max_in_flight|idle_timeout_ms|shutdown_timeout_ms|upstream_ca|managed|generation_dir|reader_validation|reader\.(bytes|strings|namespaces|records|overrides|pages|segments))='
cases=(
	"agent agent-managed.json|" "agent agent-managed.json|XDG_STATE_HOME=@R@/s1" "agent agent-managed.json|XDG_STATE_HOME="
	"agent agent-managed.json|unset:XDG_STATE_HOME" "agent agent-managed.json|XDG_STATE_HOME=relative"
	"agent agent-managed.json|unset:XDG_STATE_HOME HOME=" "agent agent-managed.json|unset:XDG_STATE_HOME unset:HOME"
	"agent agent-managed.json|HOME=" "agent agent-managed.json|DETENT_GENERATION_DIR=@R@/g1"
	"agent agent-managed.json|DETENT_GENERATION_DIR=relative-g" "agent agent-managed.json|DETENT_MANAGED_CONFIG=@R@/m2.json"
	"agent agent-managed.json|unset:XDG_STATE_HOME HOME=@R@/home2" "agent agent-plain.json|DETENT_MANAGED_CONFIG=@R@/m.json"
	"agent agent-plain.json|DETENT_MANAGED_CONFIG=@R@/m.json unset:XDG_STATE_HOME"
	"agent agent-plain.json|DETENT_MANAGED_CONFIG=relative.json" "agent agent-plain.json|"
	"agent agent-process.json|" "agent agent-process.json|DETENT_GENERATION_DIR=@R@/g1 DETENT_RUNTIME_DIR=@R@/rt2"
	"agent agent-process.json|unset:XDG_RUNTIME_DIR TMPDIR=@R@/t1" "agent agent-gen.json|"
	"agent agent-process.json|DETENT_READER_MAPPING_BYTES=4096 DETENT_READER_BYTES=1"
	"authority auth-process.json|" "authority auth-process.json|DETENT_AUTHORITY_PORT=2 DETENT_AUTHORITY_REACTORS=5 DETENT_AUTHORITY_RUNTIME_DIR=@R@/rt2"
	"authority auth-process.json|DETENT_AUTHORITY_PORT=" "authority auth-process.json|DETENT_AUTHORITY_PORT=x"
	"authority auth-process.json|DETENT_AUTHORITY_RUNTIME_DIR=relative" "authority auth-empty.json|"
	"authority auth-empty.json|unset:XDG_RUNTIME_DIR" "authority auth-empty.json|unset:XDG_RUNTIME_DIR TMPDIR=@R@/t1"
	"authority auth-empty.json|unset:XDG_RUNTIME_DIR TMP=@R@/t2" "authority auth-empty.json|XDG_RUNTIME_DIR=relative TMPDIR=@R@/t1"
	"authority auth-empty.json|XDG_RUNTIME_DIR=" "authority auth-empty.json|DETENT_AUTHORITY_WORKERS=3"
	"authority auth-empty.json|DETENT_AUTHORITY_REACTORS=0"
	"relay relay-process.json|" "relay relay-process.json|unset:XDG_RUNTIME_DIR TMPDIR=@R@/t1" "relay relay-empty.json|"
	"relay relay-empty.json|unset:XDG_RUNTIME_DIR" "relay relay-empty.json|XDG_RUNTIME_DIR=relative TEMP=@R@/t3"
)
bsame=0 btotal=0 bdirs=0 bruntime=0
: >"$out/head-dumps.txt"
for c in "${cases[@]}"; do
	what=${c%%|*} envs=${c#*|}
	role=${what%% *} file=${what#* }
	for side in m h; do
		# shellcheck disable=SC2086
		compose "$side" $envs
		fresh
		(cd "$R" && env -i "${envlist[@]}" "$R/side-$side/release_config_dump" "$role" "$R/$file") >"$R/out" 2>"$R/err" </dev/null
		x=$?
		{
			grep -E "$keys" "$R/out" | sed 's/^/out: /'
			# A parse failure prints no process line: then its exit and message are the comparison.
			if ! grep -qE "$keys" "$R/out"; then
				echo "exit $x"
				sed -e 's/^release_config_dump [a-z]*: //' -e 's/^/err: /' "$R/err"
			fi
		} | norm >"$R/b.$side"
	done
	btotal=$((btotal + 1))
	grep -q '^out: process.generation_dir=@R@/' "$R/b.h" && bdirs=$((bdirs + 1))
	grep -q '^out: process.runtime_dir=' "$R/b.h" && bruntime=$((bruntime + 1))
	if cmp -s "$R/b.m" "$R/b.h"; then
		bsame=$((bsame + 1))
	else
		echo "DIFFERENT B $what [$envs]: main's -, the head's +"
		diff -u "$R/b.m" "$R/b.h" | sed 1,2d
		status=1
	fi
	{ echo "### B $what | $envs"; cat "$R/b.h"; } >>"$out/head-dumps.txt"
done
echo "B: $bsame of $btotal identical; $bruntime printed a runtime directory, $bdirs a generation directory under @R@"
[ "$bdirs" -ge 8 ] && [ "$bruntime" -ge 25 ] || { echo "B: VACUOUS"; status=1; }
echo "== the head's runs: $out/head-runs.txt, $out/head-dumps.txt"
git diff --quiet || { echo "the checkout was left dirty"; git status --short; status=1; }
exit "$status"
