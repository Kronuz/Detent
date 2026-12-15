#!/usr/bin/env bash
# bound_port under the tests' own shell options, in $(...) and called directly: a log created after
# the first poll, and a daemon that exits without logging a port. Each fake daemon stays up after
# logging, as a real one does: bound_port reads an exited daemon as dead.
set -euo pipefail
mkdir -p .scratch; root=$(mktemp -d "$PWD/.scratch/bound-port.XXXXXX")
trap 'rm -rf "$root"' EXIT
source "$(dirname "$0")/on_failure.sh"
source "$(dirname "$0")/bound_port.sh"
(sleep 0.5; exec > "$root/late.log" 2>&1; echo "detent-authority: listening on 127.0.0.1:4321"; exec sleep 30) &
pid=$!
port=$(bound_port "$root/late.log" "$pid")
kill "$pid"; wait "$pid" || true
[[ $port == 4321 ]] || { echo "late log: got port '$port', want 4321" >&2; exit 1; }
# Called directly, as test_daemon.sh does, set -e applies inside the function too.
(sleep 0.5; exec > "$root/direct.log" 2>&1; echo "detent-relay: ready on 127.0.0.1:4322"; exec sleep 30) &
pid=$!
bound_port "$root/direct.log" "$pid" > /dev/null
kill "$pid"; wait "$pid" || true
(exit 0) &
pid=$!; wait "$pid"
if bound_port "$root/never.log" "$pid" 2>/dev/null; then echo "a daemon gone without a port returned success" >&2; exit 1; fi
echo "bound_port: late log and missing port both handled"
