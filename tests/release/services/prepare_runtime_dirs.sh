#!/usr/bin/env bash
# org.detent.prepare-runtime's command without root: the plist's shell string with /var under a
# scratch root and _detent replaced by the caller, run over nothing, again over what it made, and
# over directories at 0777. Each run leaves /var/run/detent 0755, /var/db/detent 0700 and
# /var/db/detent-agent 0755, the caller's. `lifecycle.sh launchd prepare-runtime` runs the job as root.
#   prepare_runtime_dirs.sh [PLIST]
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
plist=${1:-$here/../../../packaging/launchd/org.detent.prepare-runtime.plist}
status=0
pass() { echo "PASS $*"; }
fail() { echo "FAIL $*"; status=1; }

# The job's argv as one shell command: a `/bin/sh -c STRING` job's STRING, else the argv quoted.
command=$(python3 -I -c '
import plistlib, shlex, sys
argv = plistlib.load(open(sys.argv[1], "rb"))["ProgramArguments"]
print(argv[2] if argv[:2] == ["/bin/sh", "-c"] else shlex.join(argv))' "$plist") ||
	{ echo "setup: $plist has no ProgramArguments"; exit 2; }
root=$(mktemp -d "${TMPDIR:-/tmp}/prepare-runtime.XXXXXX") || { echo "setup: scratch root"; exit 2; }
trap 'rm -rf "$root"' EXIT
user=$(id -un) group=$(id -gn)
command=${command//\/var\//$root/var/}
command=${command//-o _detent -g _detent/-o $user -g $group}
mkdir -p "$root/var/run" "$root/var/db"

mode_owner() { if stat -c '%a %U' / >/dev/null 2>&1; then stat -c '%a %U' "$1"; else stat -f '%Lp %Su' "$1"; fi; }
check() { # WHEN
	local path mode
	for path in run/detent:755 db/detent:700 db/detent-agent:755; do
		mode=${path#*:} path=$root/var/${path%:*}
		if [ "$(mode_owner "$path" 2>/dev/null)" = "$mode $user" ]; then
			pass "$1: ${path#"$root"} is $mode $user"
		else
			fail "$1: ${path#"$root"} is '$(mode_owner "$path" 2>&1)', expected '$mode $user'"
		fi
	done
}
run() { # WHEN
	if sh -c "$command"; then pass "$1: the command exits 0"; else fail "$1: the command exits $?"; fi
	check "$1"
}

run "first run"
run "second run"
chmod 0777 "$root/var/run/detent" "$root/var/db/detent" "$root/var/db/detent-agent"
run "over 0777"
exit $status
