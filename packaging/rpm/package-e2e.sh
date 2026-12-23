#!/bin/bash
# The first run against the installed RPM (design C7, B9) in rpm.yml's rockylinux 8 container: the
# docs' blocks as a login user (run_e2e.py --installed /usr, user mode), then system mode as the
# units run it: the authority founds as `detent` with no configuration, /etc/detent stays as the
# package left it, the agent starts from the founded managed.json, and a login user reads the
# agent's generation with --system. The units' text is checked too, since a container has no
# systemd to sandbox them. Prints one PASS or FAIL line per check and exits 1 on any FAIL; `setup:`
# lines are the harness's own.
#   package-e2e.sh REPOSITORY RPM
set -uo pipefail

repository=$1
rpm=$2
status=0
pass() { echo "PASS $*"; }
fail() { echo "FAIL $*"; status=1; }
setup() { echo "setup: $*"; exit 2; }
check() { # NAME CONDITION...: PASS when the command succeeds
	local name=$1
	shift
	if "$@"; then pass "$name"; else fail "$name"; fi
}

dnf install -y curl findutils lsof openssl python3.12 shadow-utils util-linux >/dev/null || setup "tools"
dnf module install -y nodejs:20 >/dev/null || setup "node"
dnf install -y "$rpm" >/dev/null || setup "install $rpm"
authority=$(command -v detent-authority) agent=$(command -v detent-agent) detent=$(command -v detent) ||
	setup "the programs are not installed"
useradd -m alice || setup "a login user"

as() { # USER CMD...: CMD as USER with a closed environment
	local user=$1
	shift
	runuser -u "$user" -- env -i PATH=/usr/bin:/bin "$@"
}
tree() { find "$@" -printf '%p %u %g %m %y\n' 2>/dev/null | sort; find "$@" -type f -exec sha256sum {} + | sort; }
stop() { # PID: SIGTERM, then SIGKILL after 10 s
	kill "$1" 2>/dev/null
	for _ in $(seq 100); do kill -0 "$1" 2>/dev/null || return 0; sleep 0.1; done
	kill -9 "$1" 2>/dev/null
}

echo "== The package's layout"
check "no /etc/detent/detent-agent.json" test ! -e /etc/detent/detent-agent.json
check "/etc/detent is root's, 0755, holding the two samples" \
	test "$(stat -c '%U %a' /etc/detent)" = "root 755" -a "$(ls /etc/detent | tr '\n' ' ')" = \
	"detent-authority.json.sample detent-relay.json.sample "
for unit in agent authority; do
	file=/usr/lib/systemd/system/detent-$unit.service
	check "detent-$unit.service: no --config, ProtectSystem=strict, no ReadWritePaths, RestartPreventExitStatus=78" \
		bash -c 'grep -qx "ExecStart=/usr/bin/detent-$1 --system" "$2" && grep -qx ProtectSystem=strict "$2" &&
			! grep -q ReadWritePaths "$2" && grep -qx RestartPreventExitStatus=78 "$2"' _ "$unit" "$file"
done

echo "== User mode: the docs' blocks as a login user"
work=/srv/work
mkdir -p "$work" && cp -R "$repository/site" "$repository/tests" "$work/" && chown -R alice "$work" || setup "$work"
as alice HOME=/home/alice python3.12 -I "$work/tests/docs/run_e2e.py" --installed /usr --root "$work" \
	>/root/e2e.log 2>&1
rc=$?
tail -3 /root/e2e.log
check "run_e2e.py --installed /usr as alice exits 0 (exit $rc)" test "$rc" = 0

echo "== System mode, as the units run it"
etc_before=$(tree /etc/detent)
# systemd's StateDirectory (0700, 0755) and RuntimeDirectory, made by hand here.
mkdir -p /var/lib/detent /var/lib/detent-agent /run/detent &&
	chown detent:detent /var/lib/detent /var/lib/detent-agent /run/detent &&
	chmod 0700 /var/lib/detent && chmod 0755 /var/lib/detent-agent /run/detent || setup "the units' directories"
as detent "$authority" --system >/root/authority.log 2>&1 &
job=$!
ready=1
for _ in $(seq 120); do as detent "$authority" --status --system >/dev/null 2>&1 && ready=0 && break; sleep 0.5; done
check "the authority founds and serves as detent with no configuration" test "$ready" = 0
founded=/var/lib/detent/founded
check "it founded /var/lib/detent/founded" grep -Eq "founded authority [0-9a-f]{32} in $founded$" /root/authority.log
check "/etc/detent entry for entry and byte for byte as before" test "$(tree /etc/detent)" = "$etc_before"
check "no file in /etc/detent is detent's" test -z "$(find /etc/detent -user detent)"

as detent "$agent" --system >/root/agent.log 2>&1 &
agent_job=$!
token=$(sed -n 's/.*"token": "\([0-9a-f]*\)".*/\1/p' $founded/producer.json)
identity=$(sed -n 's/.*"\(cluster\|group\|epoch\)": "\([0-9a-f]*\)".*/"\1":"\2",/p' $founded/producer.json | tr -d '\n')
api() { as detent curl -fsS --cacert $founded/tls/ca.pem -H "Authorization: Bearer $token" \
	-H 'Content-Type: application/json' --data "{$identity$2}" "https://localhost:8317/$1"; }
api open '"expected_generation":0,"nonce":"00000000000000000000000000000001"' >/root/open.json
api transactions '"generation":1,"sequence":1,"namespace":"search","operations":[{"key":"search:max_results","value":{"default":25}}]' \
	>/root/publish.json
check "the founded producer credential publishes" grep -q applied /root/publish.json
got=
for _ in $(seq 60); do
	got=$(as alice HOME=/home/alice "$detent" get search:max_results --system 2>&1) && break
	sleep 0.5
done
check "alice's detent get search:max_results --system prints 25 ($got)" test "$got" = 25
out=$(as alice HOME=/home/alice "$agent" --status --system 2>&1)
check "alice's detent-agent --status --system reads the agent's generation" grep -q '^durable revision=[1-9]' <<<"$out"
check "the agent unit's store /var/lib/detent-agent is the account's, 0755" \
	test "$(stat -c '%U %a' /var/lib/detent-agent)" = "detent 755"
check "S is still the account's 0700 and /etc/detent as before" \
	test "$(stat -c '%U %a' /var/lib/detent)" = "detent 700" -a "$(tree /etc/detent)" = "$etc_before"
stop "$(cat /run/detent/detent-authority-8317.pid 2>/dev/null)"
wait "$job"
kill "$agent_job" 2>/dev/null
pkill -u detent -x detent-agent
exit $status
