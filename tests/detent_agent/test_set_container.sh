#!/bin/bash
# detent set as root and as two login users (design C4; D5, R1, R2), in rpm.yml's rockylinux 8
# container with the RPM installed: --system as a login user names the account's command, which runs
# as printed; root creates nothing with a credential named; and TWIN (detent-agent's test-only build,
# static on the runner, run as `TWIN set ...`) holds alice's set between the door's read and its
# provisioning call while bob plants S. The installed detent runs its set in the installed
# detent-agent beside it (D252). Prints one PASS or FAIL line per check and exits 1 on any FAIL;
# `setup:` lines are the harness's own.
#   test_set_container.sh TWIN RPM
set -uo pipefail

twin_binary=$1
rpm=$2
status=0
pass() { echo "PASS $*"; }
fail() { echo "FAIL $*"; status=1; }
setup() { echo "setup: $*"; exit 2; }

dnf install -y findutils openssl shadow-utils sudo util-linux >/dev/null || setup "tools"
dnf install -y "$rpm" >/dev/null || setup "install $rpm"
detent=$(command -v detent) || setup "detent is not installed"
twin=/usr/local/bin/detent-set-hooked
install -m 0755 "$twin_binary" "$twin" || setup "install the twin"
id detent >/dev/null || setup "the package's account"
useradd -m alice && useradd -m bob || setup "login users"
alice=$(id -u alice) bob=$(id -u bob)

work=/srv/work
mkdir -p "$work" && chmod 0755 "$work" || setup "$work"
openssl req -x509 -newkey rsa:2048 -nodes -subj /CN=ca -days 2 -keyout "$work/ca.key" -out "$work/ca.pem" \
	>/dev/null 2>&1 && chmod 0644 "$work/ca.pem" || setup "a CA"
hex() { od -An -tx1 -N"$1" /dev/urandom | tr -d ' \n'; }
credential() { # OWNER: c, a producer credential OWNER reads
	c=$work/producer-$1.json
	printf '{"cluster":"%s","group":"%s","epoch":"%s","token":"%s","port":1,"ca":"%s"}\n' \
		"$(hex 16)" "$(hex 16)" "$(hex 16)" "$(hex 32)" "$work/ca.pem" >"$c" && chown "$1" "$c" && chmod 0600 "$c" ||
		setup "$c"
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
check() { # USER ENV... CMD...: sets rc and got (stdout and stderr)
	got=$(as "$@" 2>&1)
	rc=$?
}

# D5 under --system: the founded credential is the account's; a login user gets the three sources
# and sudo -u detent, never a filesystem error. Root runs that command as printed, NAME and
# DEFINITION filled in: the account has no founded credential here, so the same refusal.
check alice HOME=/home/alice "$detent" set --system svc:k '{"default":1}'
want="detent: no producer credential: none in /var/lib/detent/founded/producer.json, producer_path in detent-agent.json or DETENT_PRODUCER_CONFIG; the system authority's founded credential is its account's: run sudo -u detent detent set --system NAME DEFINITION"
[ "$rc" = 1 ] && [ "$got" = "$want" ] && pass "alice's detent set --system names sudo -u detent" ||
	fail "alice's detent set --system: exit $rc: $got"
printed=${want##*: run }
printed=${printed/NAME/svc:k}
definition="'{\"default\":1}'"
printed=${printed/DEFINITION/$definition}
got=$(timeout -s KILL 60 bash -c "$printed" 2>&1)
rc=$?
[ "$rc" = 1 ] && [ "$got" = "$want" ] && pass "root runs the printed $printed: the same refusal, past argument parsing" ||
	fail "the printed $printed: exit $rc: $got"

# R1: root creates nothing, a named credential included, with a login user's HOME and no S.
credential root
before=$(snapshot /home/alice /var/lib/detent)
check root HOME=/home/alice DETENT_PRODUCER_CONFIG="$c" "$detent" set svc:k '{"default":1}'
want="detent: not as root: run as your own user, or start the system service, which runs as its account"
if [ "$rc" = 1 ] && [ "$got" = "$want" ] && [ "$before" = "$(snapshot /home/alice /var/lib/detent)" ]; then
	pass "root, alice's HOME, no S, a named credential: R1's line, nothing created"
else
	fail "root, alice's HOME: exit $rc, $(diff <(echo "$before") <(snapshot /home/alice /var/lib/detent) | tr '\n' ' '); $got"
fi
check root HOME=/root DETENT_PRODUCER_CONFIG="$c" "$detent" set svc:k '{"default":1}' --system
[ "$rc" = 1 ] && [ "$got" = "$want" ] && [ ! -e /root/.local/state/detent ] &&
	pass "root's set with --system last: R1's line, nothing created" || fail "root's --system set: exit $rc: $got"

# R2 at D5's creation: alice's set held between the door's read and its provisioning call while bob
# creates S in a 1777 parent; refused naming S and its owner, nothing created in it.
mkdir -p /srv/states /srv/holds && chmod 1777 /srv/states /srv/holds || setup "shared directories"
credential alice
hold=/srv/holds/set
as alice HOME=/home/alice XDG_STATE_HOME=/srv/states DETENT_PRODUCER_CONFIG="$c" DETENT_SET_HOLD_AT=door \
	DETENT_SET_HOLD_FILE="$hold" "$twin" set svc:k '{"default":1}' >"$work/planted.out" 2>"$work/planted.err" &
held=$!
for _ in $(seq 400); do [ -e "$hold.held" ] && break; sleep 0.05; done
if [ -e "$hold.held" ]; then
	as bob sh -c 'mkdir /srv/states/detent && chmod 0777 /srv/states/detent' || setup "bob's S"
	before=$(snapshot /srv/states)
	runuser -u alice -- touch "$hold"
	wait "$held"
	rc=$?
	want="detent: state directory /srv/states/detent is not the caller's own: owned by uid $bob, not $alice"
	if [ "$rc" = 1 ] && [ "$(cat "$work/planted.err")" = "$want" ] && [ "$before" = "$(snapshot /srv/states)" ]; then
		pass "bob's S planted at D5's creation: refused naming S and its owner, entry for entry as before"
	else
		fail "bob's S planted at D5's creation: exit $rc, /srv/states: $(snapshot /srv/states | tr '\n' ' '); $(cat "$work/planted.err")"
	fi
else
	kill "$held" 2>/dev/null
	fail "the held set never reached the door: $(cat "$work/planted.err")"
fi

exit $status
