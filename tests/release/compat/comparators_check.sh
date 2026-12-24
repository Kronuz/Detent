#!/usr/bin/env bash
# compare_fixtures.py refuses what a strict client refuses (README.md, "Comparisons"): the committed
# transcript, state and SDK reads against copies with one JSON integer as a float, one as a boolean,
# one duplicated field, and one miss under another status each FAIL naming the place; each unchanged
# copy passes. Between two runs' sets a /result digest is derived (D266): a run under fresh identities
# passes, and one whose digest is not its own /transactions body's SHA-256 fails.
#   comparators_check.sh FIXTURES
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/scratch.sh"
fixtures=$(cd "${1:?usage: comparators_check.sh FIXTURES}" && pwd)
work=$(scratch_root comparators)
trap 'rm -rf "$work"' EXIT
failures=0
python3 -I - "$fixtures" "$work" <<'EOF'
import base64, json, re, sys
fixtures, work = sys.argv[1:]
rows = [json.loads(line) for line in open(f"{fixtures}/transcript.jsonl") if line.strip()]
def answer(mode):
    out = []
    for row in rows:
        row = dict(row)
        if row.get("step") == "read app":
            body = base64.b64decode(row["body"]).decode()
            if mode == "float":
                body = re.sub(r'"namespace_revision":([0-9]+)', r'"namespace_revision":\1.0', body, count=1)
            elif mode == "bool":
                body = re.sub(r'"app:batch":1\b', '"app:batch":true', body, count=1)
            else:
                body = body.replace('"schema_version":1,', '"schema_version":1,"schema_version":1,', 1)
            row["body"] = base64.b64encode(body.encode()).decode()
        out.append(json.dumps(row, sort_keys=True))
    return "\n".join(out) + "\n"
for mode in ("float", "bool", "duplicate"):
    text = answer(mode)
    assert text != open(f"{fixtures}/transcript.jsonl").read() or mode == "x", mode
    open(f"{work}/transcript-{mode}.jsonl", "w").write(text)
state = json.load(open(f"{fixtures}/state.json"))
reads = state["authority read"]["app"]["key_revisions"]
reads["app:batch"] = float(reads["app:batch"])
json.dump(state, open(f"{work}/state-float.json", "w"), indent=1, sort_keys=True)
sdk = json.load(open(f"{fixtures}/state.json"))["sdk"]
def consumer(miss):
    return "".join(f"{k}\t{(miss if v.startswith('exit ') else v)}\n" for k, v in sdk.items())
open(f"{work}/consumer.txt", "w").write(consumer("!missing"))
open(f"{work}/consumer-corrupt.txt", "w").write(consumer("!corrupt"))
# Two runs' sets: the committed one and a run under fresh identities, whose /result digests are its own
# /transactions bodies' SHA-256 (D257); in "wrong", result 1 keeps the committed run's digest. Rows that
# carry an id raw (checksummed frames) stay out of both.
import hashlib, os
ids = dict(line.strip().split("=", 1) for line in open(f"{fixtures}/identity.env") if "=" in line)
fresh = {ids[k]: hashlib.sha256(f"fresh {k}".encode()).hexdigest()[:32] for k in ("CLUSTER", "GROUP", "EPOCH")}
def fields(row):
    return [base64.b64decode(row[f]) for f in ("request", "body") if row.get(f)]
kept = [r for r in rows if not any(bytes.fromhex(i) in data for i in fresh for data in fields(r))]
def renamed(data):
    for old, new in fresh.items():
        data = data.replace(old.encode(), new.encode())
    return data
def sha(text):
    return hashlib.sha256(base64.b64decode(text)).hexdigest()
def run(keep_digest):
    out, digests = [], {}
    for original in kept:
        row = dict(original)
        for f in ("request", "body"):
            if row.get(f):
                row[f] = base64.b64encode(renamed(base64.b64decode(row[f]))).decode()
        if "headers" in row:
            row["headers"] = json.loads(renamed(json.dumps(row["headers"]).encode()))
        if row.get("path") == "/transactions" and row.get("request"):
            digests[sha(original["request"])] = sha(row["request"])
        out.append(row)
    for row in out:
        if row.get("path") == "/result" and row.get("request") and row.get("step") != keep_digest:
            request = base64.b64decode(row["request"]).decode()
            for old, new in digests.items():
                request = request.replace(old, new)
            row["request"] = base64.b64encode(request.encode()).decode()
    return out
for name, transcript in (("committed", kept), ("fresh", run(None)), ("wrong", run("result 1"))):
    os.makedirs(f"{work}/sets/{name}")
    with open(f"{work}/sets/{name}/transcript.jsonl", "w") as out:
        out.write("".join(json.dumps(row, sort_keys=True) + "\n" for row in transcript))
    for member in ("identity.env", "state.json"):
        data = open(f"{fixtures}/{member}", "rb").read()
        open(f"{work}/sets/{name}/{member}", "wb").write(data if name == "committed" else renamed(data))
EOF
# CASE EXPECT(pass|FAIL-line pattern) ARGS...: one comparison and its verdict
case_() {
	local name=$1 expect=$2 status=0
	shift 2
	python3 -I "$here/compare_fixtures.py" "$@" >"$work/$name.txt" 2>&1 || status=$?
	if [ "$expect" = pass ]; then
		if [ "$status" = 0 ]; then echo "PASS comparators: $name passes"; else
			echo "FAIL comparators: $name: exit $status"; sed -n '1,6p' "$work/$name.txt"; failures=$((failures + 1)); fi
	elif [ "$status" = 1 ] && grep -q -- "^FAIL $expect" "$work/$name.txt"; then
		echo "PASS comparators: $name refused: $(grep -m1 -- "^FAIL $expect" "$work/$name.txt" | cut -c1-160)"
	else
		echo "FAIL comparators: $name: exit $status, no 'FAIL $expect' line"; sed -n '1,6p' "$work/$name.txt"
		failures=$((failures + 1))
	fi
}
case_ "transcript, unchanged" pass transcript "$fixtures/transcript.jsonl" "$fixtures/transcript.jsonl"
case_ "transcript, an integer as a float" "authority read app POST /read: body.namespace_revision: expected 2, got 2.0" \
	transcript "$fixtures/transcript.jsonl" "$work/transcript-float.jsonl"
case_ "transcript, an integer as a boolean" "authority read app POST /read: body.key_revisions.app:batch: expected 1, got true" \
	transcript "$fixtures/transcript.jsonl" "$work/transcript-bool.jsonl"
case_ "transcript, a duplicated field" "authority read app POST /read: body: duplicate JSON field 'schema_version'" \
	transcript "$fixtures/transcript.jsonl" "$work/transcript-duplicate.jsonl"
case_ "state, unchanged" pass state "$fixtures/state.json" "$fixtures/state.json"
case_ "state, an integer as a float" "authority read.app.key_revisions.app:batch: expected 1, got 1.0" \
	state "$fixtures/state.json" "$work/state-float.json" --sections "authority read"
case_ "consumer, every miss as the SDK's" pass consumer "$fixtures/state.json" "$work/consumer.txt"
case_ "consumer, a miss as another status" "consumer app:fresh: expected \"!missing\", got \"!corrupt\"" \
	consumer "$fixtures/state.json" "$work/consumer-corrupt.txt"
case_ "sets, fresh identities, each digest of the run's own body" pass sets "$work/sets/committed" "$work/sets/fresh"
case_ "sets, a digest not of the run's own body" "authority result 1 POST /result: request: expected" \
	sets "$work/sets/committed" "$work/sets/wrong"
[ "$failures" = 0 ] || { echo "FAIL comparators: $failures cases"; exit 1; }
echo "PASS comparators: compare_fixtures.py refuses each change a strict client refuses"
