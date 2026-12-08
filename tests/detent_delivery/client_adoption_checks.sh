#!/usr/bin/env bash
# The build checks of http-client-adoption. A failed check prints "FAIL <what>"; the exit is 1.
#   client_adoption_checks.sh private BUILD             no private HTTP client machinery in src/ and include/;
#                                                       BUILD fetched http and reactor at the manifest's pins
#   client_adoption_checks.sh profiles HTTP_SRC OLD_HTTP_SRC OUT
#                                                       configure each dependency profile into OUT; a server-only
#                                                       build fetches exactly what OLD_HTTP_SRC's server-only build does
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
failures=0
check() { # check OK WHAT
	if [ "$1" = 0 ]; then echo "ok $2"; else echo "FAIL $2"; failures=$((failures + 1)); fi
}
pin() { python3 -c 'import json,sys; print(next(d["revision"] for d in json.load(open(sys.argv[1])) if d["name"] == sys.argv[2]))' \
	"$root/cmake/dependencies.json" "$1"; }
fetched() { [ -d "$1/_deps/$2-src" ]; }
fetches() { (cd "$1/_deps" && command ls -d -- *-src | sort | tr '\n' ' '); }
compiler=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=/usr/bin/clang++ -DCMAKE_C_COMPILER=/usr/bin/clang -DCMAKE_OSX_SYSROOT=)

case "${1:-}" in
private)
	build="$2"
	# The deleted parser wiring, connection cache and asio::ssl::stream users (tools/w5 probes http-parser's pin only).
	hits="$(cd "$root" && grep -rlE 'http_parser|connection_cache|ConnectionCache|asio::ssl::stream' src include)"
	[ -z "$hits" ]; check $? "no private client machinery in src/ and include/${hits:+: $hits}"
	for name in http_lib reactor; do
		want="$(pin "$name")"
		have="$(git -C "$build/_deps/$name-src" rev-parse HEAD 2>/dev/null)"
		[ "$have" = "$want" ]; check $? "$name built from its pin $want (have ${have:-none})"
	done
	! grep -qE '^FETCHCONTENT_SOURCE_DIR_[A-Z_]+:[A-Z]+=.+' "$build/CMakeCache.txt"; check $? "no FetchContent source override"
	;;
profiles)
	http="$2" old="$3" out="$4"
	# Detent with the managed agent alone: http's client, not its server.
	cmake -S "$root" -B "$out/agent" "${compiler[@]}" -DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF \
		-DDETENT_BUILD_MANAGED_AGENT=ON -DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_TESTS=OFF >"$out/agent.log" 2>&1
	check $? "agent-only: configures"
	! fetched "$out/agent" radix_router; check $? "agent-only: no radix_router"
	fetched "$out/agent" http_lib; check $? "agent-only: fetches http"
	# http client-only: neither the router nor the compressors.
	cmake -S "$http" -B "$out/client" "${compiler[@]}" -DHTTP_BUILD_SERVER=OFF >"$out/client.log" 2>&1
	check $? "http client-only: configures"
	for dep in radix_router compressors; do
		! fetched "$out/client" $dep; check $? "http client-only: no $dep"
	done
	cmake --build "$out/client" --target client_tls_test >>"$out/client.log" 2>&1
	check $? "http client-only: builds http::client_tls"
	# http plaintext client: no OpenSSL, so no reactor and no http::client_tls.
	cmake -S "$http" -B "$out/plain" "${compiler[@]}" -DHTTP_BUILD_SERVER=OFF -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON \
		>"$out/plain.log" 2>&1
	check $? "http plaintext client: configures"
	for dep in radix_router compressors reactor; do
		! fetched "$out/plain" $dep; check $? "http plaintext client: no $dep"
	done
	! grep -q 'client_tls_test' "$out/plain/build.ninja"; check $? "http plaintext client: no http::client_tls"
	cmake --build "$out/plain" --target client_test >>"$out/plain.log" 2>&1 && "$out/plain/client_test" >>"$out/plain.log" 2>&1
	check $? "http plaintext client: builds and passes client_test"
	# http server-only: exactly what the server fetched before the client existed, nothing new.
	cmake -S "$http" -B "$out/server" "${compiler[@]}" -DHTTP_BUILD_CLIENT=OFF >"$out/server.log" 2>&1
	check $? "http server-only: configures"
	cmake -S "$old" -B "$out/old-server" "${compiler[@]}" -DHTTP_BUILD_CLIENT=OFF >"$out/old-server.log" 2>&1
	check $? "old http server-only: configures"
	have="$(fetches "$out/server")" want="$(fetches "$out/old-server")"
	echo "INFO http server-only fetches: $have"
	[ -n "$want" ] && [ "$have" = "$want" ]; check $? "http server-only: fetches the old pin's set${want:+ ($want)}"
	# The comparison sees a difference: the plaintext client's set is not the server's.
	[ "$(fetches "$out/plain")" != "$want" ]; check $? "fetch sets compare: the plaintext client's differs from the server's"
	! grep -qE 'client_test|client_tls_test' "$out/server/build.ninja"; check $? "http server-only: no client targets"
	;;
*)
	echo "usage: $0 private BUILD | profiles HTTP_SRC OLD_HTTP_SRC OUT" >&2
	exit 2
	;;
esac
echo "$([ $failures = 0 ] && echo PASSED || echo FAILED)"
[ $failures = 0 ]
