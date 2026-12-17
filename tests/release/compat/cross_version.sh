#!/usr/bin/env bash
# The cross-version job (tests/release/compat/README.md): PREV's and HEAD's binaries on each other's
# fixtures, requests, directories, configuration and CLI, and a mixed voter group. PREV and HEAD are
# checkouts. PREV's fixtures, transcript, scripts, volatile-field list and comparator come from PREV's
# checkout only, so a HEAD that re-records the fixtures changes nothing here. At release 1 PREV is the
# candidate commit, so every case runs head against head.
#   cross_version.sh PREV HEAD
#   campaign job submit --ref PREV=<tag> --inputs cmake/dependencies.json -- \
#     bash -c 'tests/release/compat/cross_version.sh "$JOB_REF_PREV" .' 
# Bash 3.2 compatible. Prints PASS, SKIP and FAIL lines; exits 1 when any case fails.
set -uo pipefail
usage="usage: cross_version.sh PREV HEAD"
prev=$(cd "${1:?$usage}" 2>/dev/null && pwd) || { echo "FAIL cross-version: setup: PREV '$1' is not a directory"; exit 2; }
head=$(cd "${2:?$usage}" 2>/dev/null && pwd) || { echo "FAIL cross-version: setup: HEAD '$2' is not a directory"; exit 2; }
compat=$prev/tests/release/compat
fixtures=$prev/tests/release/fixtures/release-1
mkdir -p .scratch
root=$(mktemp -d "$PWD/.scratch/cross-version.XXXXXX")
failures=0
run() { # WHAT CMD...: one case; its own lines go to the log, its verdict here
	local what=$1 status=0
	shift
	printf '== %s: %s\n' "$what" "$*"
	"$@" || status=$?
	if [ "$status" = 0 ]; then
		printf 'PASS cross-version: %s\n' "$what"
	else
		printf 'FAIL cross-version: %s (exit %s)\n' "$what" "$status"
		failures=$((failures + 1))
	fi
	return "$status"
}
optional() { # SCRIPT WHAT ARGS...: a case whose script PREV may not have
	local script=$compat/$1 what=$2
	shift 2
	if [ -x "$script" ]; then run "$what" "$script" "$@"; else printf 'SKIP cross-version: %s: PREV has no %s\n' "$what" "${script##*/}"; fi
}

build() { # CHECKOUT BINDIR: CHECKOUT's binaries and reader library, linked into BINDIR
	local checkout=$1 bindir=$2 build=$1/.scratch/compat-build log=$root/build-${2##*/}.log binary found
	cmake -S "$checkout" -B "$build" -DCMAKE_BUILD_TYPE=RelWithDebInfo "-DCMAKE_C_FLAGS_RELWITHDEBINFO=-O2 -g" \
		"-DCMAKE_CXX_FLAGS_RELWITHDEBINFO=-O2 -g" "-DCMAKE_CXX_COMPILER=${CXX:-/usr/bin/clang++}" \
		"-DCMAKE_C_COMPILER=${CC:-/usr/bin/clang}" -DCMAKE_OSX_SYSROOT= -DDETENT_BUILD_AUTHORITY=ON \
		-DDETENT_BUILD_RELAY=ON -DDETENT_BUILD_MANAGED_AGENT=ON -DDETENT_BUILD_EXAMPLES=OFF \
		-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=ON -DDETENT_INSTALL_TESTING=ON >"$log" 2>&1 &&
		cmake --build "$build" -j"${JOBS:-4}" --target detent-authority detent-relay detent-agent detent-reader \
			detent_reader_shared >>"$log" 2>&1 ||
		{ grep -E 'error|Error' "$log" | head -n 40; return 1; }
	# The configuration dumper (A4), when this checkout has one.
	if grep -q release_config_dump "$checkout/tests/CMakeLists.txt" 2>/dev/null; then
		cmake --build "$build" -j"${JOBS:-4}" --target release_config_dump >>"$log" 2>&1 ||
			{ grep -E 'error|Error' "$log" | head -n 40; return 1; }
	fi
	mkdir -p "$bindir"
	for binary in detent detent-agent detent-authority detent-relay; do
		found=$(find "$build" -type f -name "$binary" -perm -u+x | head -n 1)
		[ -n "$found" ] || { echo "no $binary under $build"; return 1; }
		ln -sf "$found" "$bindir/$binary"
	done
	found=$(find "$build" -type f -name release_config_dump -perm -u+x | head -n 1)
	[ -z "$found" ] || ln -sf "$found" "$bindir/release_config_dump"
	ln -sfn "$build/src/detent_reader" "$bindir/lib"
	ln -sfn "$build/generated/include" "$bindir/generated"
}

prev_commit=$(git -C "$prev" rev-parse HEAD)
head_commit=$(git -C "$head" rev-parse HEAD)
echo "PREV $prev ($prev_commit), its fixtures and comparator"
echo "HEAD $head ($head_commit)"
echo "pins: $(git -C "$head" hash-object cmake/dependencies.json) cmake/dependencies.json"
prev_bin=$root/bin-prev
head_bin=$root/bin-head
run "build HEAD" build "$head" "$head_bin" || exit 1
if [ "$prev" = "$head" ] || { [ "$prev_commit" = "$head_commit" ] && [ -z "$(git -C "$head" status --porcelain --untracked-files=no)" ]; }; then
	echo "PREV is HEAD: one build"
	ln -s "$head_bin" "$prev_bin"
else
	run "build PREV" build "$prev" "$prev_bin" || exit 1
fi

# 0. PREV's committed fixtures are the ones PREV writes: a regenerated set equals them, ids mapped.
mkdir -p "$root/prev-regenerated"
cp "$fixtures/knobs.json" "$root/prev-regenerated/"
if run "fixtures: PREV writes its committed set again" "$compat/make_fixtures.sh" "$prev_bin" "$root/prev-regenerated"; then
	run "fixtures: PREV's committed set equals the regenerated one" \
		python3 -I "$compat/compare_fixtures.py" sets "$fixtures" "$root/prev-regenerated"
fi

# 1. Forward: HEAD's SDK, agent, relay and voter on PREV's fixtures; HEAD's servers on PREV's requests.
run "forward: HEAD on PREV's fixtures and transcript" "$compat/check_fixtures.sh" "$head_bin" "$fixtures"

# 2. Backward (a one-release rollback): PREV's binaries on the fixtures and requests HEAD writes now.
# Equal storage stamps require the same state; PREV may refuse only a newer stamp, by its text.
stamp() { tar -xOf "$1/voter.tar" ./authority.history/format 2>/dev/null | tr -dc 0-9; }
mkdir -p "$root/head-fixtures"
cp "$fixtures/knobs.json" "$root/head-fixtures/"
if run "backward setup: HEAD writes PREV's fixture set" "$compat/make_fixtures.sh" "$head_bin" "$root/head-fixtures"; then
	prev_stamp=$(stamp "$fixtures")
	head_stamp=$(stamp "$root/head-fixtures")
	echo "storage stamps: PREV ${prev_stamp:-none}, HEAD ${head_stamp:-none}"
	status=0
	"$compat/check_fixtures.sh" "$prev_bin" "$root/head-fixtures" >"$root/backward.txt" 2>&1 || status=$?
	cat "$root/backward.txt"
	kept=$(sed -n 's/^kept //p' "$root/backward.txt" | tail -n 1)
	if [ "$status" = 0 ]; then
		echo "PASS cross-version: backward: PREV holds HEAD's state (stamps ${prev_stamp:-none} and ${head_stamp:-none})"
	elif [ -n "$prev_stamp" ] && [ -n "$head_stamp" ] && [ "$head_stamp" -gt "$prev_stamp" ] &&
		{ grep -rh 'authority storage format error: ' "$root/backward.txt" ${kept:+"$kept"} 2>/dev/null | head -n 1 | grep .; }; then
		echo "PASS cross-version: backward: PREV refused HEAD's newer storage stamp $head_stamp by its text"
	else
		echo "FAIL cross-version: backward: PREV on HEAD's fixtures and transcript (exit $status; stamps ${prev_stamp:-none} and ${head_stamp:-none})"
		failures=$((failures + 1))
	fi
fi

# 3. Round trip, in D5's order: PREV writes, HEAD opens the same directories and writes more, PREV
# reopens them and reads every acknowledged value.
optional fixture_roundtrip.sh "round trip: PREV, HEAD, PREV on the same directories" "$prev_bin" "$head_bin" "$fixtures/knobs.json"

# 4. A consumer built at PREV against HEAD's reader library, on PREV's agent store.
consumer() {
	local store=$root/consumer-store probes
	mkdir -p "$store"
	tar -C "$store" -xpf "$fixtures/agent.tar" || return 1
	${CC:-cc} -std=c11 -Wall -Werror -I"$prev/include" -I"$prev_bin/generated" "$prev/tests/release/install/consumer.c" \
		-L"$prev_bin/lib" -ldetent_reader -o "$root/consumer" || return 1
	probes=$(python3 -I -c 'import json, sys
for p in json.load(open(sys.argv[1]))["reads"]:
    print(",".join([p["key"]] + [f"{o}={p[o]}" for o in ("hash", "switch") if o in p]))' "$fixtures/knobs.json") || return 1
	# shellcheck disable=SC2086 # one probe per word
	DYLD_LIBRARY_PATH=$head_bin/lib LD_LIBRARY_PATH=$head_bin/lib "$root/consumer" "$store" "$(id -u)" $probes >"$root/consumer.txt" ||
		return 1
	python3 -I "$compat/compare_fixtures.py" consumer "$fixtures/state.json" "$root/consumer.txt"
}
if [ -f "$prev/tests/release/install/consumer.c" ]; then
	run "consumer: PREV's consumer on HEAD's library reads PREV's store" consumer
else
	echo "SKIP cross-version: consumer: PREV has no tests/release/install/consumer.c"
fi

# 5. Configuration, CLI and operator surfaces, from PREV's corpus, goldens and scripts.
optional config_corpus.sh "configuration: HEAD loads PREV's corpus" "$head_bin" "$prev/tests/release/fixtures/config"
optional config_corpus.sh "configuration: PREV loads HEAD's corpus restricted to PREV's keys" \
	"$prev_bin" "$head/tests/release/fixtures/config" "$prev/tests/release/fixtures/config"
optional config_strict.sh "configuration: PREV refuses keys only HEAD has" "$prev_bin" "$head/tests/release/fixtures/config"
# HEAD's loaders on PREV's corpus give the values PREV's loaders give, defaults included (A4).
effective() {
	"$compat/config_dump.sh" "$prev_bin/release_config_dump" "$prev/tests/release/fixtures/config" >"$root/prev-effective.txt" &&
		"$compat/config_dump.sh" "$head_bin/release_config_dump" "$prev/tests/release/fixtures/config" "$root/prev-effective.txt"
}
if [ -x "$compat/config_dump.sh" ] && [ -x "$prev_bin/release_config_dump" ]; then
	run "configuration: HEAD's effective values on PREV's corpus are PREV's" effective
else
	echo "SKIP cross-version: configuration effective values: PREV has no release_config_dump"
fi
optional cli_flags.sh "CLI: HEAD keeps PREV's recorded flags and exit codes" "$fixtures/cli" "$head_bin"
optional cli_flags.sh "CLI: PREV's flags a subset of HEAD's" "$prev_bin" "$head_bin"
optional operator.sh "operator: HEAD answers PREV's detent get golden" "$head_bin" "$fixtures/operator"

# 6. Peers: two HEAD voters and one PREV voter commit the same entries.
optional peers.sh "peers: two HEAD voters and one PREV voter" "$prev_bin" "$head_bin"

if [ "$failures" != 0 ]; then
	echo "FAIL cross-version: $failures cases failed (kept $root)"
	exit 1
fi
rm -rf "$root"
echo "PASS cross-version: PREV $prev_commit, HEAD $head_commit"
