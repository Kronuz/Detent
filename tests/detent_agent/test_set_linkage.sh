#!/bin/bash
# D252: detent links no TLS; detent set runs in detent-agent, which holds the HTTPS client. DETENT's
# load commands (otool -L on macOS, readelf -d's NEEDED elsewhere) name no libssl or libcrypto, and
# its symbols (a static link names no library) neither define nor import OpenSSL's entry points.
# Prints one PASS or FAIL line per check; exits 1 on any FAIL, 2 on setup.
#   test_set_linkage.sh DETENT
set -uo pipefail
detent=${1:?usage: test_set_linkage.sh DETENT}
[ -x "$detent" ] || { echo "setup: $detent is missing"; exit 2; }
status=0
case $(uname -s) in
Darwin)
	libraries=$(otool -L "$detent" | tail -n +2) || { echo "setup: otool -L $detent"; exit 2; }
	symbols=$(nm "$detent" 2>/dev/null) ;;
*)
	dynamic=$(readelf -d "$detent") || { echo "setup: readelf -d $detent"; exit 2; }
	libraries=$(grep NEEDED <<<"$dynamic")
	symbols=$( { nm "$detent"; nm -D "$detent"; } 2>/dev/null) ;;
esac
[ -n "$symbols" ] || { echo "setup: nm read no symbols from $detent"; exit 2; }
tls=$(grep -Ei 'lib(ssl|crypto)' <<<"$libraries")
if [ -z "$tls" ]; then
	echo "PASS detent's linked libraries name no libssl or libcrypto: $(awk '{print $1, $2}' <<<"$libraries" | tr '\n' ' ')"
else
	echo "FAIL detent links TLS: $(tr '\n' ' ' <<<"$tls")"
	status=1
fi
entry=$(grep -E '[[:space:]]_?(OPENSSL_init_ssl|OPENSSL_init_crypto|SSL_CTX_new|RAND_bytes)$' <<<"$symbols")
if [ -z "$entry" ]; then
	echo "PASS detent names no OpenSSL entry point (OPENSSL_init_ssl, OPENSSL_init_crypto, SSL_CTX_new, RAND_bytes)"
else
	echo "FAIL detent names OpenSSL's entry points: $(tr '\n' ' ' <<<"$entry")"
	status=1
fi
exit $status
