#!/bin/bash
# Last-mile reads (docs/design/last-mile-reads.md, docs/perf/last-mile-reads.md): builds the tree in the
# current directory with the probes from this script's own tree, writes the release workload's stores,
# and measures the read cells.
#   last-mile-reads.sh prepare OUT        light: Release build (LLVM 23.1.2, Python binding), the Rust
#       probe crate, the S4 and S1000 stores under OUT
#   last-mile-reads.sh prepare-core OUT   light: as prepare, the C probe alone (no bindings, no `detent`)
#   last-mile-reads.sh measure OUT CELL...   exclusive: six A/A pairs per cell (last-mile-reads.py)
#   last-mile-reads.sh compare OUT BASE CELL...   exclusive: six rounds per cell of base, head, head', base'
#       (BASE and OUT from prepare or prepare-core; OUT's stores; each arm its own build's probe)
#   last-mile-reads.sh smoke OUT          light: every cell at its smallest size
#   last-mile-reads.sh profile-prepare OUT [counters]   light: the probe, the core and `detent` with
#       first-read-probe.py's marks (absolute times; `detent get` marked too) and the spawn hook library under
#       OUT/profile (the marked sources are restored after the build); `counters` builds with
#       DETENT_READ_COUNTERS=ON, and C2's records carry each first read's counters
#   last-mile-reads.sh profile OUT CELL...   as measure, with the marked build; runs carry mark medians, and
#       process cells run under the hook (exec, the child's marks, exit and reap on one clock)
#   last-mile-reads.sh profile-smoke OUT CELL...   light: as smoke, with the marked build and the hook
set -euo pipefail
llvm=/usr/local/opt/llvm/bin
python=/usr/local/bin/python3
sdk=$(sed -n 's/^-isysroot //p' "$("$llvm/clang++" --version | sed -n 's/^Configuration file: //p')")
probes=$(cd "$(dirname "$0")" && pwd)

prepare() {
	local tree=$PWD out build core=${2:-}
	mkdir -p "$1"
	out=$(cd "$1" && pwd)
	build=$tree/.scratch/lmr-build
	"$llvm/clang++" --version | tee "$out/toolchain.txt"
	grep -q 'clang version 23.1.2' "$out/toolchain.txt"
	git -C "$tree" rev-parse HEAD | tee "$out/commit.txt"
	cat > "$out/targets.cmake" <<EOF
add_executable(lmr_probe "$probes/last-mile-reads-probe.cc")
target_link_libraries(lmr_probe PRIVATE detent::reader detent::testing_store detent::agent_store)
EOF
	echo "cmake_language(DEFER CALL include \"$out/targets.cmake\")" > "$out/defer.cmake"
	cmake -S "$tree" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PROJECT_detent_INCLUDE="$out/defer.cmake" \
		-DCMAKE_CXX_COMPILER="$llvm/clang++" -DCMAKE_C_COMPILER="$llvm/clang" -DCMAKE_OSX_SYSROOT="$sdk" \
		-DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_EXAMPLES=OFF \
		-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=OFF -DDETENT_READ_COUNTERS=OFF \
		-DDETENT_BUILD_PYTHON=ON -DPython3_EXECUTABLE="$python" >/dev/null
	grep -Eq '^CMAKE_BUILD_TYPE:[A-Z]+=Release$' "$build/CMakeCache.txt"
	grep -Eq '^DETENT_READ_COUNTERS:[A-Z]+=OFF$' "$build/CMakeCache.txt"
	grep -Eq 'set\(CMAKE_CXX_COMPILER_VERSION "23\.1\.2[".]' "$build"/CMakeFiles/*/CMakeCXXCompiler.cmake
	mkdir -p "$out/bin" "$out/python"
	if [[ $core ]]; then
		cmake --build "$build" -j4 --target lmr_probe
		cp "$build/lmr_probe" "$out/bin/"
		file "$out/bin/lmr_probe"
		stores "$out"
		return
	fi
	cmake --build "$build" -j4 --target lmr_probe detent-reader detent_python detent_reader_shared
	cp "$build/lmr_probe" "$build/src/detent" "$out/bin/"
	cp "$build"/bindings/python/detent*.so "$out/python/"
	cp "$build"/src/detent_reader/libdetent_reader*.dylib "$out/python/"
	# The extension keeps its build-tree rpath; the Rust probe finds libdetent_reader under python/.
	# The Rust probe: a crate that depends on bindings/rust by path, built --release offline.
	rm -rf "$out/rust"
	mkdir -p "$out/rust/src"
	cp "$probes/last-mile-reads-rust.rs" "$out/rust/src/main.rs"
	cat > "$out/rust/Cargo.toml" <<EOF
[package]
name = "lmr-rust"
version = "0.1.0"
edition = "2021"

[dependencies]
detent-rust = { path = "$tree/bindings/rust" }

[profile.release]
debug = false
EOF
	cargo --version | tee -a "$out/toolchain.txt"
	# A dependency's rustc-link-arg does not reach the binary: the rpath is given here.
	DETENT_BUILD_DIR=$build CARGO_TARGET_DIR=$out/rust/target RUSTFLAGS="-C link-arg=-Wl,-rpath,$out/python" \
		cargo build --release --offline \
		--manifest-path "$out/rust/Cargo.toml"
	cp "$out/rust/target/release/lmr-rust" "$out/bin/lmr_rust"
	file "$out"/bin/* "$out"/python/*
	stores "$out"
	echo '{}' > "$out/detent-agent.json"
}

stores() {
	local out=$1 shape
	for shape in S4 S1000; do
		rm -rf "$out/store-$shape"
		"$out/bin/lmr_probe" generate "$out/store-$shape" "$shape" | tee "$out/store-$shape.json"
		du -sk "$out/store-$shape" | tee -a "$out/store-$shape.json"
	done
}

profile_prepare() {
	local tree=$PWD out build counters=OFF files="src/detent_reader/core.cc src/detent_local/prepared_reader.cc src/detent_local/lazy_page_access.cc src/detent_agent/main.cc"
	[[ ${2:-} == counters ]] && counters=ON
	out=$(cd "$1" && pwd)
	build=$tree/.scratch/lmr-profile-build
	mkdir -p "$out/profile/bin"
	# shellcheck disable=SC2086
	git -C "$tree" diff --quiet -- $files || { echo "profile-prepare: marked files have local changes" >&2; return 1; }
	cat > "$out/profile/targets.cmake" <<TARGETS
add_executable(lmr_probe "$probes/last-mile-reads-probe.cc")
target_compile_definitions(lmr_probe PRIVATE LMR_FRP=1)
target_compile_options(lmr_probe PRIVATE -include "$out/profile/frp.hh")
target_link_libraries(lmr_probe PRIVATE detent::reader detent::testing_store)
add_library(lmr_hook SHARED "$probes/last-mile-reads-probe.cc")
target_compile_definitions(lmr_hook PRIVATE LMR_HOOK=1)
TARGETS
	echo "cmake_language(DEFER CALL include \"$out/profile/targets.cmake\")" > "$out/profile/defer.cmake"
	# shellcheck disable=SC2064,SC2086
	trap "git -C '$tree' checkout -- $files" RETURN
	"$python" -I "$probes/first-read-probe.py" mark "$tree" "$out/profile/frp.hh"
	# The same marks, dumped with absolute times (the hook's clock) as one LMRFRP line.
	cat > "$out/profile/frp.hh" <<'HEADER'
#pragma once
// Last-mile profile marks (docs/perf/last-mile-reads.sh): first-read-probe.py's, dumped to stderr at exit
// with absolute mach_absolute_time nanoseconds when FRP is set.
#include <cstdio>
#include <cstdlib>
#include <mach/mach_time.h>
namespace frp {
struct M { const char *label; unsigned long long t; };
inline M marks[256];
inline int count = 0;
inline void mark(const char *label) {
	if (count < 256)
		marks[count++] = {label, mach_absolute_time()};
}
struct Dump {
	~Dump() {
		if (!std::getenv("FRP") || count < 1)
			return;
		mach_timebase_info_data_t b{};
		mach_timebase_info(&b);
		std::fprintf(stderr, "LMRFRP [");
		for (int i = 0; i < count; ++i)
			std::fprintf(stderr, "%s[\"%s\",%llu]", i ? "," : "", marks[i].label, marks[i].t * b.numer / b.denom);
		std::fprintf(stderr, "]\n");
	}
};
inline Dump dump;
} // namespace frp
#define FRP(label) frp::mark(label)
HEADER
	# `detent get`'s own steps: main, the configuration, the read's arguments, the lookup, the print.
	"$python" -I - "$tree/src/detent_agent/main.cc" "$out/profile/frp.hh" <<'MARK'
import sys
from pathlib import Path
path, header = Path(sys.argv[1]), sys.argv[2]
text = f'#include "{header}"\n' + path.read_text()
for old, new in [
    ("\tg_executable = argv[0];\n", "\tFRP(\"main\");\n\tg_executable = argv[0];\n"),
    ("\t\tg_config = detent_agent::load_config(args);\n", "\t\tg_config = detent_agent::load_config(args);\n\t\tFRP(\"cli.config\");\n"),
    ("\tconst detent::Reader reader(*g_generation_dir,", "\tFRP(\"cli.args\");\n\tconst detent::Reader reader(*g_generation_dir,"),
    ("\tauto found = read();\n", "\tFRP(\"cli.open\");\n\tauto found = read();\n\tFRP(\"cli.lookup\");\n"),
    ("\t\tstd::printf(\"%lld\\n\", static_cast<long long>(found.value));\n",
     "\t\tstd::printf(\"%lld\\n\", static_cast<long long>(found.value));\n\t\tFRP(\"cli.print\");\n"),
]:
    if text.count(old) != 1:
        sys.exit(f"main.cc: no single anchor {old!r}")
    text = text.replace(old, new)
path.write_text(text)
MARK
	cmake -S "$tree" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PROJECT_detent_INCLUDE="$out/profile/defer.cmake" \
		-DCMAKE_CXX_COMPILER="$llvm/clang++" -DCMAKE_C_COMPILER="$llvm/clang" -DCMAKE_OSX_SYSROOT="$sdk" \
		-DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_EXAMPLES=OFF \
		-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=OFF -DDETENT_READ_COUNTERS=$counters >/dev/null
	grep -Eq "^DETENT_READ_COUNTERS:[A-Z]+=$counters\$" "$build/CMakeCache.txt"
	cmake --build "$build" -j4 --target lmr_probe detent-reader lmr_hook
	cp "$build/lmr_probe" "$build/src/detent" "$build/liblmr_hook.dylib" "$out/profile/bin/"
	if [[ -f $out/bin/lmr_rust ]]; then cp "$out/bin/lmr_rust" "$out/profile/bin/"; fi
}

case ${1:-} in
prepare) prepare "${2:?OUT}" ;;
prepare-core) prepare "${2:?OUT}" core ;;
compare) LMR_BASE=$(cd "${3:?BASE}" && pwd) "$python" -I "$probes/last-mile-reads.py" measure "${2:?OUT}" "${@:4}" ;;
profile-prepare) profile_prepare "${2:?OUT}" "${3:-}" ;;
profile) LMR_BIN=$(cd "${2:?OUT}" && pwd)/profile/bin LMR_HOOK=$(cd "$2" && pwd)/profile/bin/liblmr_hook.dylib "$python" -I "$probes/last-mile-reads.py" measure "$2" "${@:3}" ;;
profile-smoke) LMR_BIN=$(cd "${2:?OUT}" && pwd)/profile/bin LMR_HOOK=$(cd "$2" && pwd)/profile/bin/liblmr_hook.dylib "$python" -I "$probes/last-mile-reads.py" smoke "$2" "${@:3}" ;;
measure) "$python" -I "$probes/last-mile-reads.py" measure "${2:?OUT}" "${@:3}" ;;
smoke) "$python" -I "$probes/last-mile-reads.py" smoke "${2:?OUT}" "${@:3}" ;;
*) echo "usage: $0 prepare OUT | prepare-core OUT | measure OUT CELL... | compare OUT BASE CELL... | smoke OUT [CELL...] | profile-prepare OUT [counters] | profile OUT CELL... | profile-smoke OUT CELL..." >&2; exit 2 ;;
esac
