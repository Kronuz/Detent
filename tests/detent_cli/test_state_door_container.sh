#!/bin/bash
# The state directory's door as root and as a second login user (design C3a; R1, R2, B10, N36), in
# rpm.yml's rockylinux 8 container: the installed detent-authority starts, and test_state_door's
# `probe` for the door's read and provisioning call (built static on the runner). Prints one PASS or
# FAIL line per check and exits 1 on any FAIL; `setup:` lines are the harness's own.
#   test_state_door_container.sh TEST_STATE_DOOR RPM
set -uo pipefail

probe_binary=$1
rpm=$2
status=0
pass() { echo "PASS $*"; }
fail() { echo "FAIL $*"; status=1; }
setup() { echo "setup: $*"; exit 2; }

dnf install -y acl findutils shadow-utils util-linux >/dev/null || setup "tools"
dnf install -y "$rpm" >/dev/null || setup "install $rpm"
door=/usr/local/bin/test_state_door
install -m 0755 "$probe_binary" "$door" || setup "install test_state_door"
authority=$(command -v detent-authority) || setup "detent-authority is not installed"

useradd -m alice && useradd -m bob || setup "login users"
alice=$(id -u alice) bob=$(id -u bob)
none='detent-authority: no configuration file: pass --config FILE or create detent-authority.json'
remedy='detent-authority: not as root: run as your own user, or start the system service, which runs as its account'
# systemd's StateDirectory=detent with StateDirectoryMode=0700 (packaging/systemd), made by hand here.
mkdir -p /var/lib/detent && chown detent:detent /var/lib/detent && chmod 0700 /var/lib/detent
mkdir -p /srv/states && chmod 1777 /srv/states

snapshot() { # DIR...: every entry with its owner and mode, for "entry for entry as before"
	find "$@" -printf '%p %u %m %y\n' 2>/dev/null | sort
}
as() { # USER CMD...: CMD as USER with a closed environment (env's own settings follow USER)
	local user=$1
	shift
	if [ "$user" = root ]; then env -i PATH=/usr/bin:/bin "$@"; else runuser -u "$user" -- env -i PATH=/usr/bin:/bin "$@"; fi
}
# expect NAME CODE STDERR DIRS -- USER ENV... CMD...: the exit, the whole stderr, and DIRS unchanged.
expect() {
	local name=$1 code=$2 want=$3 dirs=$4
	shift 5
	local before after got rc
	before=$(snapshot $dirs)
	got=$(as "$@" 2>&1 >/dev/null)
	rc=$?
	after=$(snapshot $dirs)
	if [ "$rc" != "$code" ]; then
		fail "$name: exit $rc, want $code (stderr: $got)"
	elif [ "$got" != "$want" ]; then
		fail "$name: stderr \"$got\", want \"$want\""
	elif [ "$before" != "$after" ]; then
		fail "$name: entries changed: $(diff <(echo "$before") <(echo "$after") | tr '\n' ' ')"
	else
		pass "$name"
	fi
}
# probe NAME WANT DIRS -- USER ENV... read|provision [--system]: the door's one-line answer, DIRS unchanged.
probe() {
	local name=$1 want=$2 dirs=$3
	shift 4
	local before after got
	before=$(snapshot $dirs)
	got=$(as "$@" 2>&1)
	after=$(snapshot $dirs)
	if [ "$got" != "$want" ]; then
		fail "$name: \"$got\", want \"$want\""
	elif [ "$before" != "$after" ]; then
		fail "$name: entries changed: $(diff <(echo "$before") <(echo "$after") | tr '\n' ' ')"
	else
		pass "$name"
	fi
}
# status NAME -- USER ENV... --status ...: release 1's answer with no authority: exit 1, `not reachable`.
status_check() {
	local name=$1
	shift 2
	local out rc
	out=$(as "$@" 2>/dev/null)
	rc=$?
	if [ "$rc" = 1 ] && [[ "$out" == "not reachable: "* ]]; then pass "$name"; else fail "$name: exit $rc, stdout \"$out\""; fi
}

echo "== R1: root, where a start would found"
mkdir -p /home/alice/state && chown alice:alice /home/alice/state
expect "root start, HOME alice's, no S" 64 "$none"$'\n'"$remedy" "/home/alice /var/lib/detent" -- \
	root HOME=/home/alice "$authority"
expect "root start, XDG_STATE_HOME alice's, no S" 64 "$none"$'\n'"$remedy" "/home/alice /root /var/lib/detent" -- \
	root HOME=/root XDG_STATE_HOME=/home/alice/state "$authority"
expect "root --system start beside the account's S" 64 "$none"$'\n'"$remedy" "/var/lib/detent /etc/detent" -- \
	root HOME=/root "$authority" --system
chown root:root /var/lib/detent
expect "root --system start beside a root-owned S" 64 "$none"$'\n'"$remedy" "/var/lib/detent /etc/detent" -- \
	root HOME=/root "$authority" --system
probe "root provisioning beside a root-owned S" \
	"config: state directory /var/lib/detent: ${remedy#detent-authority: }" "/var/lib/detent" -- \
	root HOME=/root "$door" probe provision --system
chown detent:detent /var/lib/detent
probe "root provisioning, HOME alice's" \
	"config: state directory /home/alice/.local/state/detent: ${remedy#detent-authority: }" "/home/alice" -- \
	root HOME=/home/alice "$door" probe provision
status_check "root --status --system" -- root HOME=/root "$authority" --status --system

echo "== R2: a second login user, S not the caller's own"
s=/srv/states/detent
reset() { rm -rf "$s" /home/bob/target; }
foreign() { # NAME REASON: bob's start, read and provisioning beside the S the caller set up
	local reason="state directory $s is not the caller's own: $2"
	expect "$1: start" 78 "detent-authority: $reason" "/srv/states" -- bob HOME=/home/bob XDG_STATE_HOME=/srv/states "$authority"
	probe "$1: read" "foreign: $2" "/srv/states" -- bob HOME=/home/bob XDG_STATE_HOME=/srv/states "$door" probe read
	probe "$1: provisioning" "config: $reason" "/srv/states" -- \
		bob HOME=/home/bob XDG_STATE_HOME=/srv/states "$door" probe provision
}
reset; runuser -u alice -- mkdir -m 0777 "$s" && chmod 0777 "$s"
foreign "S alice's at 0777" "owned by uid $alice, not $bob"
reset; runuser -u bob -- mkdir "$s" && chmod 0770 "$s"
foreign "S bob's at 0770" "group- or other-writable (mode 0770)"
reset; runuser -u bob -- mkdir -m 0700 /home/bob/target && runuser -u bob -- ln -s /home/bob/target "$s"
foreign "S a link to bob's own directory" "a symbolic link"
[ -z "$(ls -A /home/bob/target)" ] && pass "S a link: nothing created in its target" || fail "S a link: its target holds entries"
reset; runuser -u bob -- sh -c "echo x > $s"
foreign "S a file of bob's" "not a directory"

echo "== R2 by POSIX ACL: a named entry's rights are masked by the group bits"
reset; runuser -u bob -- mkdir -m 0700 "$s" && runuser -u bob -- setfacl -m "u:alice:rwx" "$s"
foreign "S bob's with alice's write entry" "group- or other-writable (mode 0770)"
runuser -u bob -- chmod g-w "$s"
probe "S bob's, alice's entry under a mask without write: read" "own" "/srv/states" -- \
	bob HOME=/home/bob XDG_STATE_HOME=/srv/states "$door" probe read
runuser -u alice -- touch "$s/x" 2>/dev/null && fail "alice wrote in bob's S through a masked entry" ||
	pass "alice cannot write in bob's S through a masked entry"
# An ancestor of alice's, any user's to write in: the walk refuses it and creates nothing below it.
p=/srv/states/alice-parent
runuser -u alice -- mkdir -m 0777 "$p" && runuser -u alice -- chmod 0777 "$p" || setup "alice's parent"
probe "bob's provisioning below alice's parent" \
	"config: state directory $p/detent: managed directory component $p is owned by uid $alice, not the caller (uid $bob) or root" \
	"$p" -- bob HOME=/home/bob XDG_STATE_HOME="$p" "$door" probe provision
rm -rf "$p"
# A link another user planted in the sticky directory is refused by its owner; the caller's own is
# followed (D282), and S is created where it leads.
l=/srv/states/linked
runuser -u bob -- mkdir -m 0700 /home/bob/linked && runuser -u alice -- ln -s /home/bob/linked "$l" || setup "alice's link"
probe "bob's provisioning through alice's link" \
	"config: state directory $l/detent: managed directory component $l is a symbolic link owned by uid $alice, not the caller (uid $bob) or root" \
	"/home/bob/linked" -- bob HOME=/home/bob XDG_STATE_HOME="$l" "$door" probe provision
rm -f "$l" && runuser -u bob -- ln -s /home/bob/linked "$l" || setup "bob's link"
probe "bob's provisioning through his own link" "own" "/home/alice" -- \
	bob HOME=/home/bob XDG_STATE_HOME="$l" "$door" probe provision
[ "$(stat -c '%u %a' /home/bob/linked/detent)" = "$bob 700" ] && pass "the S through bob's link is bob's, 0700" ||
	fail "the S through bob's link: $(stat -c '%u %a' /home/bob/linked/detent 2>&1)"
rm -rf "$l" /home/bob/linked
# Bob's own parent, searchable by others, whose default entry grants alice write: the S it creates is
# bob's, its mask empty.
p=/srv/states/bob-parent
runuser -u bob -- mkdir -m 0711 "$p" && runuser -u bob -- chmod 0711 "$p" &&
	runuser -u bob -- setfacl -d -m "u:alice:rwx,m::rwx,o::rwx" "$p" || setup "bob's parent with a default entry"
probe "bob's provisioning below his parent's default entry" "own" "/home/alice" -- \
	bob HOME=/home/bob XDG_STATE_HOME="$p" "$door" probe provision
[ "$(stat -c '%u %a' "$p/detent")" = "$bob 700" ] && pass "the S below the default entry is bob's, its mask empty" ||
	fail "the S below the default entry: $(stat -c '%u %a' "$p/detent"); $(getfacl -p "$p/detent" 2>&1 | tr '\n' ' ')"
runuser -u alice -- touch "$p/detent/x" 2>/dev/null && fail "alice wrote in bob's S through an inherited entry" ||
	pass "alice cannot write in bob's S through an inherited entry"
rm -rf "$p"

echo "== Provisioning's modes under a umask that clears the owner's bits"
q=/srv/states/umask
got=$(runuser -u bob -- sh -c "umask 0777; exec env -i PATH=/usr/bin:/bin HOME=/home/bob XDG_STATE_HOME=$q/b $door probe provision" 2>&1)
modes=$(stat -c '%a' "$q" "$q/b" "$q/b/detent" 2>&1 | tr '\n' ' ')
[ "$got" = own ] && [ "$modes" = "700 700 700 " ] && pass "bob's provisioning under umask 0777: each new component private" ||
	fail "bob's provisioning under umask 0777: \"$got\", modes $modes"
rm -rf "$q"

echo "== B10: release 1's answers where S cannot be searched or located"
reset; runuser -u bob -- mkdir -m 0000 "$s"
expect "S bob's at 0000: start" 64 "$none" "/srv/states" -- bob HOME=/home/bob XDG_STATE_HOME=/srv/states "$authority"
status_check "S bob's at 0000: --status" -- bob HOME=/home/bob XDG_STATE_HOME=/srv/states "$authority" --status
probe "S bob's at 0000: read" "absent" "/srv/states" -- bob HOME=/home/bob XDG_STATE_HOME=/srv/states "$door" probe read
expect "HOME and XDG_STATE_HOME unset: start" 64 "$none" "/home/bob" -- bob XDG_CONFIG_HOME=/home/bob/.config "$authority"
status_check "HOME and XDG_STATE_HOME unset: --status" -- bob XDG_CONFIG_HOME=/home/bob/.config "$authority" --status
status_check "a login user's --status --system" -- bob HOME=/home/bob "$authority" --status --system

echo "== N36: --system, the package's S the account's"
probe "bob's provisioning --system, S the account's at 0700" \
	"config: state directory /var/lib/detent: open directory: Permission denied" "/var/lib/detent" -- \
	bob HOME=/home/bob "$door" probe provision --system
expect "bob's --system start, S the account's at 0700" 64 "$none" "/var/lib/detent" -- bob HOME=/home/bob "$authority" --system
chmod 0755 /var/lib/detent
detent=$(id -u detent)
probe "bob's provisioning --system, S the account's at 0755" \
	"config: state directory /var/lib/detent is not the caller's own: owned by uid $detent, not $bob" "/var/lib/detent" -- \
	bob HOME=/home/bob "$door" probe provision --system
expect "bob's --system start, S the account's at 0755" 78 \
	"detent-authority: state directory /var/lib/detent is not the caller's own: owned by uid $detent, not $bob" \
	"/var/lib/detent" -- bob HOME=/home/bob "$authority" --system
chmod 0700 /var/lib/detent

echo "== The pass path: the caller's own S"
reset
probe "bob's provisioning, S absent" "own" "/home/alice" -- bob HOME=/home/bob XDG_STATE_HOME=/srv/states "$door" probe provision
[ "$(stat -c '%u %a %F' "$s")" = "$bob 700 directory" ] && pass "provisioning created S 0700, bob's" ||
	fail "provisioning made S $(stat -c '%u %a %F' "$s")"
probe "bob's read of his S" "own" "/srv/states" -- bob HOME=/home/bob XDG_STATE_HOME=/srv/states "$door" probe read
# A start beside his own S founds there (authority-founding); detached, then stopped.
runuser -u bob -- mkdir -m 0700 /home/bob/run
got=$(as bob HOME=/home/bob XDG_STATE_HOME=/srv/states "$authority" --runtime-dir /home/bob/run --daemonize 2>&1 >/dev/null)
rc=$?
if [ "$rc" = 0 ] && grep -Eq "founded authority [0-9a-f]{32} in $s/founded\$" <<<"$got" &&
	[ "$(stat -c '%u %a' "$s/founded/detent-authority.json")" = "$bob 600" ]; then
	pass "bob's start beside his S founds there"
else
	fail "bob's start beside his S: exit $rc, stderr \"$got\""
fi
pid=$(cat /home/bob/run/detent-authority-8317.pid 2>/dev/null) && kill "$pid"
exit $status
