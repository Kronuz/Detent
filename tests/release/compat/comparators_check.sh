#!/usr/bin/env bash
# compare_fixtures.py refuses what a strict client refuses (README.md, "Comparisons"): the committed
# transcript, state and SDK reads against copies with one JSON integer as a float, one as a boolean,
# one duplicated field, and one miss under another status each FAIL naming the place; each unchanged
# copy passes.
#   comparators_check.sh FIXTURES
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
fixtures=$(cd "${1:?usage: comparators_check.sh FIXTURES}" && pwd)
mkdir -p "$PWD/.scratch"
work=$(mktemp -d "$PWD/.scratch/comparators.XXXXXX")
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
[ "$failures" = 0 ] || { echo "FAIL comparators: $failures cases"; exit 1; }
echo "PASS comparators: compare_fixtures.py refuses each change a strict client refuses"
