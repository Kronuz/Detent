#!/bin/bash
# The agent's default source as root and as two login users (design C5; R1, R2, D4, B9), in rpm.yml's
# rockylinux 8 container with the RPM installed. A start held between detent get's read and the
# agent's provisioning call is a sibling detent-agent script that waits for a file, then runs the
# installed agent. Prints one PASS or FAIL line per check and exits 1 on any FAIL; `setup:` lines are
# the harness's own.
#   test_agent_default_source_container.sh RPM
set -uo pipefail

rpm=$1
status=0
pass() { echo "PASS $*"; }
fail() { echo "FAIL $*"; status=1; }
setup() { echo "setup: $*"; exit 2; }

dnf install -y findutils openssl shadow-utils util-linux >/dev/null || setup "tools"
dnf install -y "$rpm" >/dev/null || setup "install $rpm"
detent=$(command -v detent) && agent=$(command -v detent-agent) || setup "detent and detent-agent are not installed"
id detent >/dev/null || setup "the package's account"
useradd -m alice && useradd -m bob || setup "login users"
alice=$(id -u alice) bob=$(id -u bob)

work=/srv/work
mkdir -p "$work" && chmod 0755 "$work" || setup "$work"
openssl req -x509 -newkey rsa:2048 -nodes -subj /CN=ca -days 2 -keyout "$work/ca.key" -out "$work/ca.pem" \
	>/dev/null 2>&1 && chmod 0644 "$work/ca.pem" || setup "a CA"
hex() { od -An -tx1 -N"$1" /dev/urandom | tr -d ' \n'; }
managed() { # OWNER: m, a managed file OWNER reads
	m=$work/managed-$1.json
	printf '{"cluster":"%s","namespaces":["svc"],"token":"%s","address":"127.0.0.1","port":1,"hostname":"localhost","ca":"%s"}\n' \
		"$(hex 16)" "$(hex 24)" "$work/ca.pem" >"$m" && chown "$1" "$m" && chmod 0600 "$m" || setup "$m"
}
snapshot() { find "$@" -printf '%p %u %m %y\n' 2>/dev/null | sort; }
as() { # USER ENV... CMD...: CMD as USER with a closed environment, killed after 60 s (exit 137)
	local user=$1
	shift
	if [ "$user" = root ]; then
		timeout -s KILL 60 env -i PATH=/usr/bin:/bin "$@"
	else
		timeout -s KILL 60 runuser -u "$user" -- env -i PATH=/usr/bin:/bin "$@"
	fi
}
# check USER ENV... CMD...: sets rc and got (stdout and stderr), through a file an agent CMD starts
# cannot hold open.
check() {
	as "$@" >"$work/got" 2>&1
	rc=$?
	got=$(cat "$work/got")
}

# R1 and D4: root initializes nothing implicitly. With a login user's HOME and no S, root's read
# with a managed file named gives release 1's answer and creates nothing.
managed root
before=$(snapshot /home/alice)
check root HOME=/home/alice DETENT_RUNTIME_DIR=/run/root-get "$detent" get svc:k --managed "$m"
if [ "$rc" = 1 ] && grep -qF "detent: open journal directory: No such file or directory" <<<"$got" &&
	[ "$before" = "$(snapshot /home/alice)" ]; then
	pass "root, alice's HOME, no S: release 1's answer, nothing created"
else
	fail "root, alice's HOME, no S: exit $rc, /home/alice: $(diff <(echo "$before") <(snapshot /home/alice) | tr '\n' ' '); $got"
fi
mkdir -p /root/.local/state/detent/agent && chmod 0700 /root/.local/state/detent /root/.local/state/detent/agent ||
	setup "root's empty store"
before=$(snapshot /root/.local)
check root HOME=/root DETENT_RUNTIME_DIR=/run/root-get "$detent" get svc:k --managed "$m"
if [ "$rc" = 1 ] && grep -qF "detent: managed store is missing: initialize it first" <<<"$got" &&
	[ "$before" = "$(snapshot /root/.local)" ]; then
	pass "root, its own empty S/agent: release 1's managed store is missing, nothing created"
else
	fail "root, its own empty S/agent: exit $rc; $got"
fi

# R2 at D4's creation: alice's start held between detent get's read and the agent's provisioning
# call while bob creates S in a 1777 parent; refused naming S and its owner, nothing created in it.
mkdir -p /srv/states && chmod 1777 /srv/states || setup "/srv/states"
held=/srv/held
mkdir -p "$held" && chown alice "$held" && chmod 0700 "$held" || setup "$held"
cp "$detent" "$held/detent" || setup "detent beside the hold" # a copy: detent starts the sibling of its resolved path
cat >"$held/detent-agent" <<EOF || setup "the hold"
#!/bin/sh
: >"$held/started"
while [ ! -e "$held/release" ]; do sleep 0.05; done
exec "$agent" "\$@"
EOF
chown alice "$held/detent-agent" && chmod 0700 "$held/detent-agent" || setup "the hold's mode"
managed alice
as alice HOME=/home/alice XDG_STATE_HOME=/srv/states DETENT_RUNTIME_DIR="$held/run" "$held/detent" get svc:k --managed "$m" \
	>"$work/planted.out" 2>"$work/planted.err" &
get=$!
for _ in $(seq 400); do [ -e "$held/started" ] && break; sleep 0.05; done
if [ -e "$held/started" ]; then
	as bob sh -c 'mkdir /srv/states/detent && chmod 0777 /srv/states/detent' || setup "bob's S"
	before=$(snapshot /srv/states)
	runuser -u alice -- touch "$held/release"
	wait "$get"
	rc=$?
	want="state directory /srv/states/detent is not the caller's own: owned by uid $bob, not $alice"
	if [ "$rc" = 1 ] && grep -qF "$want" "$work/planted.err" && [ "$before" = "$(snapshot /srv/states)" ]; then
		pass "bob's S planted at D4's creation: refused naming S and its owner, entry for entry as before"
	else
		fail "bob's S planted at D4's creation: exit $rc, /srv/states: $(snapshot /srv/states | tr '\n' ' '); $(cat "$work/planted.err")"
	fi
else
	kill "$get" 2>/dev/null
	fail "the held start never ran: $(cat "$work/planted.err")"
fi

# B9: with nothing named, a login user's system read is the system agent's store, never S.
check alice HOME=/home/alice "$detent" get svc:k --system --default 7
[ "$rc" = 0 ] && [ "$got" = 7 ] && pass "alice's detent get --system --default 7 prints 7" ||
	fail "alice's detent get --system --default 7: exit $rc: $got"
check alice HOME=/home/alice "$detent" get svc:k --system
[ "$rc" = 1 ] && [ "$got" = "ERR unavailable: svc:k (no durable local generation available)" ] &&
	pass "alice's detent get --system: the system store's answer" ||
	fail "alice's detent get --system: exit $rc: $got"
check alice HOME=/home/alice "$agent" --status --system
[ "$rc" = 1 ] && [ "$(sed -n 1p <<<"$got")" = "not running" ] &&
	grep -q '^local generation unavailable: ' <<<"$(sed -n 2p <<<"$got")" &&
	pass "alice's detent-agent --status --system: the generation line" ||
	fail "alice's detent-agent --status --system: exit $rc: $got"

exit $status
