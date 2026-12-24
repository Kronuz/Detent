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
. "$(dirname "${BASH_SOURCE[0]}")/../services/scratch.sh"
usage="usage: cross_version.sh PREV HEAD"
prev=$(cd "${1:?$usage}" 2>/dev/null && pwd) || { echo "FAIL cross-version: setup: PREV '$1' is not a directory"; exit 2; }
head=$(cd "${2:?$usage}" 2>/dev/null && pwd) || { echo "FAIL cross-version: setup: HEAD '$2' is not a directory"; exit 2; }
compat=$prev/tests/release/compat
fixtures=$prev/tests/release/fixtures/release-1
root=$(scratch_root cross-version)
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
		-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=ON -DDETENT_INSTALL_TESTING=ON -DDETENT_BUILD_PYTHON=ON >"$log" 2>&1 &&
		cmake --build "$build" -j"${JOBS:-4}" --target detent-authority detent-relay detent-agent detent-reader \
			detent_reader_shared detent_testing_shared detent_python >>"$log" 2>&1 ||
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
	ln -sfn "$build" "$bindir/build"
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
		{ grep -rhE "authority storage format error: .* is in storage format $head_stamp; this build reads storage format $prev_stamp; run a Detent release that reads format $head_stamp " \
			"$root/backward.txt" ${kept:+"$kept"} 2>/dev/null | head -n 1 | grep .; }; then
		echo "PASS cross-version: backward: PREV refused HEAD's newer storage stamp $head_stamp by its text"
	else
		echo "FAIL cross-version: backward: PREV on HEAD's fixtures and transcript (exit $status; stamps ${prev_stamp:-none} and ${head_stamp:-none})"
		failures=$((failures + 1))
	fi
fi

# 3. Round trip, in D5's order: PREV writes, HEAD opens the same directories and writes more, PREV
# reopens them and reads every acknowledged value.
optional fixture_roundtrip.sh "round trip: PREV, HEAD, PREV on the same directories" "$prev_bin" "$head_bin" "$fixtures/knobs.json"

# 3b. The authority image: HEAD's voter recovers PREV's checkpointed directory, and PREV recovers HEAD's.
optional image_roundtrip.sh "image: HEAD recovers PREV's voter image, PREV recovers HEAD's" "$prev_bin" "$head_bin" "$fixtures/knobs.json"

# 4. Consumers built at PREV against HEAD's reader library, on PREV's agent store: the C consumer and
# the Python and Rust bindings' consumers read every probe as PREV's SDK did, each naming the library
# it loaded (HEAD's commit); then PREV's binding tests (the scenarios) run on HEAD's library.
head_version=$(git -C "$head" rev-parse HEAD)
# Exports, not env(1): macOS drops DYLD_* when it starts a protected binary such as /usr/bin/env.
on_head() { (export DYLD_LIBRARY_PATH=$head_bin/lib LD_LIBRARY_PATH=$head_bin/lib && "$@"); }
consumer_probes() {
	python3 -I -c 'import json, sys
for p in json.load(open(sys.argv[1]))["reads"]:
    print(",".join([p["key"]] + [f"{o}={p[o]}" for o in ("hash", "switch") if o in p]))' "$fixtures/knobs.json"
}
# NAME OUTPUT: OUTPUT's first line is HEAD's detent_version(); the rest compare with PREV's SDK reads
consumer_compare() {
	local loaded
	loaded=$(head -n 1 "$2")
	case $loaded in
	*+"$head_version") echo "PASS consumer $1: loaded HEAD's library ($loaded)" ;;
	*) echo "FAIL consumer $1: loaded '$loaded', not HEAD's library (+$head_version)"; return 1 ;;
	esac
	python3 -I "$compat/compare_fixtures.py" consumer "$fixtures/state.json" "$2"
}
consumer_store() {
	rm -rf "$root/consumer-store" && mkdir -p "$root/consumer-store" && tar -C "$root/consumer-store" -xpf "$fixtures/agent.tar"
}
consumer_c() {
	local probes
	consumer_store || return 1
	${CC:-cc} -std=c11 -Wall -Werror -I"$prev/include" -I"$prev_bin/generated" "$prev/tests/release/install/consumer.c" \
		-L"$prev_bin/lib" -ldetent_reader -o "$root/consumer" || return 1
	probes=$(consumer_probes) || return 1
	on_head "$root/consumer" >"$root/consumer-c.txt" || return 1
	# shellcheck disable=SC2086 # one probe per word
	on_head "$root/consumer" "$root/consumer-store" "$(id -u)" $probes >>"$root/consumer-c.txt" || return 1
	consumer_compare C "$root/consumer-c.txt"
}
# FindPython3 caches the interpreter as _Python3_EXECUTABLE unless the configure named Python3_EXECUTABLE.
python_binary() {
	local python
	python=$(sed -n 's/^_\{0,1\}Python3_EXECUTABLE:[A-Z]*=//p' "$prev_bin/build/CMakeCache.txt" | head -n 1)
	[ -x "$python" ] || { echo "FAIL cross-version: no Python3_EXECUTABLE in $prev_bin/build/CMakeCache.txt" >&2; return 1; }
	echo "$python"
}
consumer_python() {
	local probes module python
	consumer_store || return 1
	probes=$(consumer_probes) || return 1
	module=$(dirname "$(find "$prev_bin/build/bindings/python" -name 'detent*.so' | head -n 1)")
	python=$(python_binary) || return 1
	# Not -I, which drops PYTHONPATH, the module's only path; -s skips the user site.
	# shellcheck disable=SC2086 # one probe per word
	PYTHONPATH=$module on_head "$python" -s "$prev/tests/release/install/consumer.py" "$root/consumer-store" \
		"$(id -u)" $probes >"$root/consumer-python.txt" || return 1
	consumer_compare Python "$root/consumer-python.txt"
}
consumer_rust() {
	local probes
	consumer_store || return 1
	probes=$(consumer_probes) || return 1
	DETENT_BUILD_DIR=$prev_bin/build CARGO_TARGET_DIR=$root/rust-target cargo build --quiet --offline \
		--manifest-path "$prev/tests/release/install/rust-consumer/Cargo.toml" || return 1
	# shellcheck disable=SC2086 # one probe per word
	on_head "$root/rust-target/debug/detent-consumer" "$root/consumer-store" "$(id -u)" $probes >"$root/consumer-rust.txt" ||
		return 1
	consumer_compare Rust "$root/consumer-rust.txt"
}
binding_tests() {
	mkdir -p "$root/binding-tests"
	local module testing python
	python=$(python_binary) || return 1
	module=$(dirname "$(find "$prev_bin/build/bindings/python" -name 'detent*.so' | head -n 1)")
	testing=$(find "$prev_bin/build/src/detent_testing" -name 'libdetent_testing.*' -type f | head -n 1)
	PYTHONPATH=$module DETENT_TESTING_LIB=$testing DETENT_TEST_ROOT=$root/binding-tests \
		DETENT_SCENARIOS=$prev/bindings/tests/scenarios.json on_head "$python" "$prev/bindings/python/tests/test_detent.py" ||
		return 1
	(cd "$prev/bindings/rust" && DETENT_BUILD_DIR=$prev_bin/build CARGO_TARGET_DIR=$root/rust-binding-target \
		DETENT_SCENARIOS=$prev/bindings/tests/scenarios.json on_head cargo test --quiet)
}
if [ -f "$prev/tests/release/install/consumer.c" ]; then
	run "consumer: PREV's C consumer on HEAD's library reads PREV's store" consumer_c
else
	echo "SKIP cross-version: consumer: PREV has no tests/release/install/consumer.c"
fi
if [ -f "$prev/tests/release/install/consumer.py" ]; then
	run "consumer: PREV's Python binding on HEAD's library reads PREV's store" consumer_python
	run "consumer: PREV's Rust binding on HEAD's library reads PREV's store" consumer_rust
	run "bindings: PREV's Python and Rust binding tests on HEAD's library" binding_tests
else
	echo "SKIP cross-version: binding consumers: PREV has no tests/release/install/consumer.py"
fi

# 5. Configuration, CLI and operator surfaces, from PREV's corpus, goldens and scripts.
optional config_corpus.sh "configuration: HEAD loads PREV's corpus" "$head_bin" "$prev/tests/release/fixtures/config"
optional config_corpus.sh "configuration: PREV loads HEAD's corpus restricted to PREV's keys" \
	"$prev_bin" "$head/tests/release/fixtures/config" "$prev/tests/release/fixtures/config"
optional config_strict.sh "configuration: PREV refuses keys only HEAD has" "$prev_bin" "$head/tests/release/fixtures/config"
# HEAD's loaders on PREV's corpus and PREV's operator inputs (its inputs.txt rows) give the values
# PREV's loaders give, defaults included (A4).
effective() {
	"$compat/config_dump.sh" "$prev_bin/release_config_dump" "$prev/tests/release/fixtures/config" >"$root/prev-effective.txt" &&
		"$compat/config_dump.sh" --later "$head_bin/release_config_dump" "$prev/tests/release/fixtures/config" \
			"$root/prev-effective.txt" "$head/tests/release/fixtures/config"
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
