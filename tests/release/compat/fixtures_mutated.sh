#!/usr/bin/env bash
# check_fixtures.sh reads the voter and relay directories whole: a copy of FIXTURES with one byte
# flipped in a history file of voter.tar, then one in relay.tar, each FAILs naming that file.
#   fixtures_mutated.sh BINDIR FIXTURES
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
bin=${1:?usage: fixtures_mutated.sh BINDIR FIXTURES}
fixtures=$(cd "${2:?usage: fixtures_mutated.sh BINDIR FIXTURES}" && pwd)
mkdir -p "$PWD/.scratch"
work=$(mktemp -d "$PWD/.scratch/fixtures-mutated.XXXXXX")
failures=0
# NAME ARCHIVE MEMBER_PREFIX FAIL_PATTERN: the copy, its flipped byte, and the verdict
mutated() {
	local name=$1 archive=$2 prefix=$3 pattern=$4 dir=$work/$1 status=0 member
	cp -Rp "$fixtures" "$dir"
	member=$(python3 -I - "$fixtures/$archive" "$dir/$archive" "$prefix" <<'EOF'
import io, sys, tarfile
source, out, prefix = sys.argv[1:]
with tarfile.open(source) as old, tarfile.open(out, "w", format=tarfile.USTAR_FORMAT) as new:
    flipped = None
    for info in old.getmembers():
        data = old.extractfile(info).read() if info.isfile() else None
        if data and flipped is None and info.name.startswith(prefix) and len(data) > 192:
            data = data[:192] + bytes([data[192] ^ 1]) + data[193:]
            flipped = info.name
        new.addfile(info, io.BytesIO(data) if data is not None else None)
if flipped is None:
    sys.exit(f"no member {prefix}* over 192 bytes")
print(flipped.rsplit("/", 1)[1])
EOF
	) || { echo "FAIL fixtures-mutated: $name: the mutation"; failures=$((failures + 1)); return; }
	bash "$here/check_fixtures.sh" "$bin" "$dir" >"$work/$name.txt" 2>&1 || status=$?
	if [ "$status" != 0 ] && grep -q "^FAIL files: $pattern" "$work/$name.txt"; then
		echo "PASS fixtures-mutated: $name ($member) refused: $(grep -m1 "^FAIL files: $pattern" "$work/$name.txt" | cut -c1-200)"
	else
		echo "FAIL fixtures-mutated: $name ($member): exit $status, no 'FAIL files: $pattern' line"
		grep -E '^(FAIL|PASS files)' "$work/$name.txt" | head -n 8
		failures=$((failures + 1))
	fi
}
mutated voter-history voter.tar ./authority.history/base- "authority [a-z]* base-"
mutated relay-mirror relay.tar ./mirror/m- "relay [a-z]* "
[ "$failures" = 0 ] || { echo "FAIL fixtures-mutated: $failures cases (kept $work)"; exit 1; }
rm -rf "$work"
echo "PASS fixtures-mutated: a flipped history-file byte in either directory fails check_fixtures.sh"
