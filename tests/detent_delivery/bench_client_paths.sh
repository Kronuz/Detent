#!/usr/bin/env bash
# The A/B of bench_client_paths: Detent at BASE (main's private clients) against this tree.
#   bench_client_paths.sh build BASE_SRC OUT [CMAKE_ARGS...]   build both into OUT/{a,b}
#   bench_client_paths.sh run OUT PAIRS WORKLOAD:COUNT...     PAIRS rotating-order rounds (A, B, A) per workload
# BASE_SRC gets this tree's bench source and a CMake rule; main's https_client.hh needs http-parser.
# run prints one JSON line per process, tagged "arm":"a"|"b"|"a2" (A again, the A/A) and "pair":N.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
flags=(-DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=/usr/bin/clang++ -DCMAKE_C_COMPILER=/usr/bin/clang -DCMAKE_OSX_SYSROOT=
	-DDETENT_BUILD_AUTHORITY=ON -DDETENT_BUILD_RELAY=ON -DDETENT_BUILD_MANAGED_AGENT=ON
	-DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_BENCHMARKS=ON -DDETENT_BUILD_TESTS=ON)
case "$1" in
build)
	base="$2" out="$3"
	shift 3
	mkdir -p "$out"
	cp "$here/bench_client_paths.cc" "$base/tests/detent_delivery/bench_client_paths.cc"
	if ! grep -q bench_client_paths "$base/tests/detent_delivery/CMakeLists.txt"; then
		cat >>"$base/tests/detent_delivery/CMakeLists.txt" <<'CMAKE'
add_executable(bench_client_paths bench_client_paths.cc)
target_link_libraries(bench_client_paths PRIVATE detent::delivery_transport detent::distribution_http http_parser::http_parser
  detent::relay_mirror_service)
target_compile_definitions(bench_client_paths PRIVATE DETENT_BENCH_RELAY=1)
CMAKE
	fi
	# -U drops an override an earlier build left in a reused cache; B's CMAKE_ARGS may set one again.
	unset_overrides=(-UFETCHCONTENT_SOURCE_DIR_HTTP_LIB -UFETCHCONTENT_SOURCE_DIR_REACTOR)
	cmake -S "$base" -B "$out/a" "${flags[@]}" "${unset_overrides[@]}" >"$out/a.configure.log"
	cmake -S "$root" -B "$out/b" "${flags[@]}" "${unset_overrides[@]}" "$@" >"$out/b.configure.log"
	cmake --build "$out/a" -j4 --target bench_client_paths
	cmake --build "$out/b" -j4 --target bench_client_paths
	OPENSSL_CONF="$root/tests/detent_authority/tls_ambient.cnf" cmake -DOUTPUT="$out/certs" -DOPENSSL="$(command -v openssl)" \
		-P "$root/tests/detent_authority/tls_certificates.cmake"
	for arm in a b; do
		source_dir="$(sed -n 's/^FETCHCONTENT_SOURCE_DIR_HTTP_LIB:[A-Z]*=//p' "$out/$arm/CMakeCache.txt")"
		echo "arm $arm: http ${source_dir:-pinned} at $(git -C "${source_dir:-$out/$arm/_deps/http_lib-src}" rev-parse HEAD 2>/dev/null || echo unknown)"
	done
	;;
run)
	out="$2" pairs="$3"
	shift 3
	for spec in "$@"; do
		workload="${spec%%:*}" count="${spec##*:}"
		for ((pair = 1; pair <= pairs; pair++)); do
			# A, B and A again (the A/A), the order rotating each pair.
			arms=(a b a2)
			order=("${arms[@]:pair % 3}" "${arms[@]:0:pair % 3}")
			for arm in "${order[@]}"; do
				line="$("$out/${arm%2}/tests/detent_delivery/bench_client_paths" "$out/certs" "$workload" "$count")"
				echo "{\"arm\":\"$arm\",\"pair\":$pair,${line#\{}"
			done
		done
	done
	;;
*)
	echo "usage: $0 build BASE_SRC OUT [CMAKE_ARGS...] | run OUT PAIRS WORKLOAD:COUNT..." >&2
	exit 2
	;;
esac
