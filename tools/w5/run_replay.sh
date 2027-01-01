#!/usr/bin/env bash
# Replays the HTTP request set against the detent-authority of one build tree (tools/w5/http_replay.py).
#   tools/w5/run_replay.sh BUILD_DIR OUT_DIR [PORT]
# Builds the TLS fixture in BUILD_DIR/tests/detent_authority/tls-fixture when it is not there.
# Exits 1 when a request meant to reach a route does not get that route's status.
set -euo pipefail
build=${1:?build dir}
out=${2:?output dir}
port=${3:-18317}
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
certificates="$build/tests/detent_authority/tls-fixture"
if [ ! -f "$certificates/ca.pem" ]; then
	OPENSSL_CONF="$root/tests/detent_authority/tls_ambient.cnf" cmake -DOUTPUT="$certificates" \
		-DOPENSSL="$(command -v openssl)" -P "$root/tests/detent_authority/tls_certificates.cmake"
fi
exec python3 -I "$here/http_replay.py" --daemon "$build/src/detent-authority" \
	--certificates "$certificates" --out "$out" --port "$port"
