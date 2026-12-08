#!/bin/bash
# Last-mile reads (docs/design/last-mile-reads.md, docs/perf/last-mile-reads.md): builds the tree in the
# current directory with the probes from this script's own tree, writes the release workload's stores,
# and measures the read cells.
#   last-mile-reads.sh prepare OUT        light: Release build (LLVM 23.1.2, Python binding), the Rust
#       probe crate, the S4 and S1000 stores under OUT
#   last-mile-reads.sh measure OUT CELL...   exclusive: six A/A pairs per cell (last-mile-reads.py)
#   last-mile-reads.sh smoke OUT          light: every cell at its smallest size
#   last-mile-reads.sh profile-prepare OUT   light: the probe and the core with first-read-probe.py's
#       marks under OUT/profile (the marked sources are restored after the build)
#   last-mile-reads.sh profile OUT CELL...   as measure, with the marked build; runs carry mark medians
set -euo pipefail
llvm=/usr/local/opt/llvm/bin
python=/usr/local/bin/python3
sdk=$(sed -n 's/^-isysroot //p' "$("$llvm/clang++" --version | sed -n 's/^Configuration file: //p')")
probes=$(cd "$(dirname "$0")" && pwd)

prepare() {
	local tree=$PWD out build
	mkdir -p "$1"
	out=$(cd "$1" && pwd)
	build=$tree/.scratch/lmr-build
	"$llvm/clang++" --version | tee "$out/toolchain.txt"
	grep -q 'clang version 23.1.2' "$out/toolchain.txt"
	git -C "$tree" rev-parse HEAD | tee "$out/commit.txt"
	cat > "$out/targets.cmake" <<EOF
add_executable(lmr_probe "$probes/last-mile-reads-probe.cc")
target_link_libraries(lmr_probe PRIVATE detent::reader detent::testing_store)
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
	cmake --build "$build" -j4 --target lmr_probe detent-reader detent_python detent_reader_shared
	mkdir -p "$out/bin" "$out/python"
	cp "$build/lmr_probe" "$build/src/detent" "$out/bin/"
	cp "$build"/bindings/python/detent*.so "$out/python/"
	cp "$build"/src/detent_reader/libdetent_reader*.dylib "$out/python/"
	# The extension and the Rust probe find libdetent_reader beside them.
	for so in "$out"/python/detent*.so; do
		install_name_tool -add_rpath "$out/python" "$so" 2>/dev/null || true
	done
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
	DETENT_BUILD_DIR=$build CARGO_TARGET_DIR=$out/rust/target cargo build --release --offline \
		--manifest-path "$out/rust/Cargo.toml"
	cp "$out/rust/target/release/lmr-rust" "$out/bin/lmr_rust"
	install_name_tool -add_rpath "$out/python" "$out/bin/lmr_rust" 2>/dev/null || true
	file "$out"/bin/* "$out"/python/*
	for shape in S4 S1000; do
		rm -rf "$out/store-$shape"
		"$out/bin/lmr_probe" generate "$out/store-$shape" "$shape" | tee "$out/store-$shape.json"
		du -sk "$out/store-$shape" | tee -a "$out/store-$shape.json"
	done
	echo '{}' > "$out/detent-agent.json"
}

profile_prepare() {
	local tree=$PWD out build files="src/detent_reader/core.cc src/detent_local/prepared_reader.cc src/detent_local/lazy_page_access.cc"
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
TARGETS
	echo "cmake_language(DEFER CALL include \"$out/profile/targets.cmake\")" > "$out/profile/defer.cmake"
	# shellcheck disable=SC2064,SC2086
	trap "git -C '$tree' checkout -- $files" RETURN
	"$python" -I "$probes/first-read-probe.py" mark "$tree" "$out/profile/frp.hh"
	cmake -S "$tree" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PROJECT_detent_INCLUDE="$out/profile/defer.cmake" \
		-DCMAKE_CXX_COMPILER="$llvm/clang++" -DCMAKE_C_COMPILER="$llvm/clang" -DCMAKE_OSX_SYSROOT="$sdk" \
		-DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_EXAMPLES=OFF \
		-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=OFF -DDETENT_READ_COUNTERS=OFF >/dev/null
	cmake --build "$build" -j4 --target lmr_probe
	cp "$build/lmr_probe" "$out/profile/bin/"
	cp "$out/bin/detent" "$out/bin/lmr_rust" "$out/profile/bin/"
}

case ${1:-} in
prepare) prepare "${2:?OUT}" ;;
profile-prepare) profile_prepare "${2:?OUT}" ;;
profile) LMR_BIN=$(cd "${2:?OUT}" && pwd)/profile/bin "$python" -I "$probes/last-mile-reads.py" measure "$2" "${@:3}" ;;
measure) "$python" -I "$probes/last-mile-reads.py" measure "${2:?OUT}" "${@:3}" ;;
smoke) "$python" -I "$probes/last-mile-reads.py" smoke "${2:?OUT}" "${@:3}" ;;
*) echo "usage: $0 prepare OUT | measure OUT CELL... | smoke OUT [CELL...] | profile-prepare OUT | profile OUT CELL..." >&2; exit 2 ;;
esac
