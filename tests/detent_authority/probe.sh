#!/bin/sh
# usage: probe.sh RUNS STREAMS LOADS : instrumented multivoter --snapshots test under TSan + busy loops
T=.scratch/tsan
python3 - <<'PY'
s = open("tests/detent_authority/test_multivoter.py").read()
s = s.replace("    deadline = time.monotonic() + 10\n    while time.monotonic() < deadline:\n        try:\n            status, body = send()",
 "    deadline = time.monotonic() + 10\n    seen = []\n    while time.monotonic() < deadline:\n        try:\n            status, body = send()")
s = s.replace("        if status == 200:\n            return body\n        time.sleep(0.02)\n    raise AssertionError(f\"request failed: {what}\")",
 "        if status == 200:\n            return body\n        seen.append((round(time.monotonic() - deadline + 10, 2), status, str(body)[:100]))\n        time.sleep(0.02)\n    raise AssertionError(f\"request failed: {what}: {len(seen)} refusals, first {seen[:2]} last {seen[-2:]}\")")
open("tests/detent_authority/probe_multivoter.py", "w").write(s)
PY
pids=""; trap 'kill $pids 2>/dev/null; rm -f tests/detent_authority/probe_multivoter.py' EXIT
i=0; while [ $i -lt $3 ]; do yes >/dev/null & pids="$pids $!"; i=$((i+1)); done
stream() { n=0; while [ $n -lt $1 ]; do s=$(date +%s)
  out=$(python3 tests/detent_authority/probe_multivoter.py $T/src/detent-authority $T/tests/detent_authority/tls-fixture --snapshots 2>&1 | tail -3 | tr '\n' ' ')
  case "$out" in *Error*|*Traceback*) echo "FAIL stream $2 run $((n+1)) [$(( $(date +%s) - s )) s]: $out";; *) echo "ok stream $2 run $((n+1)) [$(( $(date +%s) - s )) s]";; esac
  n=$((n+1)); done; }
k=0; w=""; while [ $k -lt $2 ]; do stream $1 $k & w="$w $!"; k=$((k+1)); done
wait $w
