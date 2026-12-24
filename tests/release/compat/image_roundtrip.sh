#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# The authority image across versions, on one voter directory: PREV's voter, its log limit at the
# floor (64 entries, so a checkpoint at 32), applies one-key transactions until its directory holds
# an image (`DTAIMG..`); HEAD's voter recovers that directory and must read every acknowledged value;
# HEAD applies more until it writes an image of its own; PREV recovers that and must read every value
# again. A directory without the image it waits for fails, so the case never passes on the log alone.
#   image_roundtrip.sh PREV_BINDIR HEAD_BINDIR KNOBS
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/fixture_lib.sh"
LEG=image
usage="usage: image_roundtrip.sh PREV_BINDIR HEAD_BINDIR KNOBS"
prev_bin=$(cd "${1:?$usage}" && pwd)
head_bin=$(cd "${2:?$usage}" && pwd)
fixture_setup "$prev_bin" "$(cd "$(dirname "${3:?$usage}")" && pwd)/$(basename "$3")"
{
	printf 'CLUSTER=%s\nGROUP=%s\nEPOCH=%s\n' "$(hex 16)" "$(hex 16)" "$(hex 16)"
	printf 'WRITER_TOKEN=%s\nREADER_TOKEN=%s\nRELAY_TOKEN=%s\n' "$(hex 24)" "$(hex 24)" "$(hex 24)"
} >"$root/identity.env"
fixture_configs run "$root/identity.env"
"$python" -I - "$config/detent-authority.json" <<'EOF'
import json, sys
config = json.load(open(sys.argv[1]))
config["consensus_limits"] = {"log_entries": 64}
open(sys.argv[1], "w").write(json.dumps(config))
EOF
voter=$case_dir/state

images() { # each image header under the voter directory: FILE:OFFSET:MAGIC:SHA-256 of its first 64 bytes
	"$python" -I - "$voter" <<'EOF'
import hashlib, os, re, sys
for base, _, names in os.walk(sys.argv[1]):
    for name in sorted(names):
        path = os.path.join(base, name)
        data = open(path, "rb").read()
        for found in re.finditer(rb"DTAIMG[0-9]{2}", data):
            head = hashlib.sha256(data[found.start() : found.start() + 64]).hexdigest()[:16]
            print(f"{os.path.relpath(path, sys.argv[1])}:{found.start()}:{found.group().decode()}:{head}")
EOF
}
new_image() { # BEFORE: an image header not in BEFORE's list
	images >"$root/images.now"
	grep -v -x -F -f "$1" "$root/images.now" >"$root/images.new"
}
churn() { # GENERATION OUT: one session of 40 transactions, fencing GENERATION
	transcript churn "$2" --count 40 --expected-generation "$1" --port "$port" --ca "$TLS/ca.pem" \
		--identity "$IDENTITY_FILE" --knobs "$KNOBS" >/dev/null || fail "$2: the transactions"
}
read_all() { transcript reads "$1" --port "$port" --ca "$TLS/ca.pem" --identity "$IDENTITY_FILE" --knobs "$KNOBS"; }
holds() { # WHAT STATE
	read_all "$root/now.json"
	compare state "$2" "$root/now.json" --sections "authority read" >"$root/compare.txt" ||
		{ grep FAIL "$root/compare.txt"; fail "$1: an acknowledged value differs"; }
	pass "$1: every acknowledged value reads the same"
}
swap() { # BINDIR: restarts the voter from BINDIR on the same directory
	stop_daemon authority "${authority[@]}" --status
	use_binaries "$1" authority
	recovers "voter directory: ${1##*/}'s authority recovers its image" start_authority
}

: >"$root/images.none"
start_authority
churn 0 "$root/prev-churn.jsonl"
wait_until "$READY_SECONDS" "PREV's voter: an image in its directory" new_image "$root/images.none"
note "PREV's image: $(head -n 1 "$root/images.new")"
cp "$root/images.now" "$root/images.prev"
read_all "$root/prev.json"
pass "PREV wrote 40 transactions and an image"

swap "$head_bin"
holds "upgrade: HEAD's voter on PREV's image" "$root/prev.json"
churn 1 "$root/head-churn.jsonl"
wait_until "$READY_SECONDS" "HEAD's voter: an image of its own" new_image "$root/images.prev"
note "HEAD's image: $(head -n 1 "$root/images.new")"
read_all "$root/head.json"
pass "HEAD wrote 40 more transactions and an image"

swap "$prev_bin"
holds "rollback: PREV's voter on HEAD's image" "$root/head.json"
stop_daemon authority "${authority[@]}" --status
keep=0
pass "PREV's and HEAD's voters each recovered the other's image"
