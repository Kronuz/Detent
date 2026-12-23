#!/bin/bash
# Founding as the system account and the planted-S race (design C3b; D1, D240, R2), in rpm.yml's
# rockylinux 8 container: the installed detent-authority refuses --system with S absent, founds
# under --system beside the RPM's samples, and the stop-hooked twin (built static on the runner) holds a login user's start between
# the table read and the door's provisioning call while a second login user plants S. Prints one
# PASS or FAIL line per check and exits 1 on any FAIL; `setup:` lines are the harness's own.
#   test_founding_container.sh STOP_HOOKED RPM
set -uo pipefail

twin_binary=$1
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

dnf install -y curl findutils shadow-utils util-linux >/dev/null || setup "tools"
dnf install -y "$rpm" >/dev/null || setup "install $rpm"
twin=/usr/local/bin/detent-authority-stop-hooked
install -m 0755 "$twin_binary" "$twin" || setup "install the stop-hooked twin"
authority=$(command -v detent-authority) || setup "detent-authority is not installed"
useradd -m alice && useradd -m bob || setup "login users"
alice=$(id -u alice) bob=$(id -u bob)
mkdir -p /srv/states /srv/holds && chmod 1777 /srv/states /srv/holds || setup "shared directories"
logs=/root/founding-logs
mkdir -p "$logs"

as() { # USER CMD...: CMD as USER with a closed environment
	local user=$1
	shift
	if [ "$user" = root ]; then env -i PATH=/usr/bin:/bin "$@"; else runuser -u "$user" -- env -i PATH=/usr/bin:/bin "$@"; fi
}
tree() { # DIR...: every entry with owner, group, mode and type, then every file's digest
	find "$@" -printf '%p %u %g %m %y\n' 2>/dev/null | sort
	find "$@" -type f -exec sha256sum {} + 2>/dev/null | sort
}
ready() { # USER ARGS...: --status answers 0 within 60 s
	local user=$1
	shift
	for _ in $(seq 120); do
		as "$user" "$@" --status >/dev/null 2>&1 && return 0
		sleep 0.5
	done
	return 1
}
stop() { # PID: SIGTERM, then SIGKILL after 10 s
	kill "$1" 2>/dev/null
	for _ in $(seq 100); do kill -0 "$1" 2>/dev/null || return 0; sleep 0.1; done
	kill -9 "$1" 2>/dev/null
}
daemon() { cat /run/detent/detent-authority-8317.pid 2>/dev/null; } # the --system authority's pid

echo "== --system with S absent (review F5): 78 naming S, nothing created"
[ -e /var/lib/detent ] && setup "/var/lib/detent exists before the unit's directories"
system_before=$(tree /var/lib)
as detent timeout 60 "$authority" --system >"$logs/system-absent.log" 2>&1
rc=$?
check "the account's --system start with /var/lib/detent absent exits EX_CONFIG (exit $rc)" test "$rc" = 78
check "its stderr names /var/lib/detent" grep -qF "state directory /var/lib/detent: " "$logs/system-absent.log"
check "it creates nothing: /var/lib as before, no /run/detent" test "$(tree /var/lib)" = "$system_before" -a ! -e /run/detent

# systemd's StateDirectory=detent (0700) and RuntimeDirectory=detent, made by hand here.
mkdir -p /var/lib/detent /run/detent && chown detent:detent /var/lib/detent /run/detent &&
	chmod 0700 /var/lib/detent && chmod 0755 /run/detent || setup "the unit's directories"

echo "== System founding as the account, beside the RPM's samples"
etc_before=$(tree /etc/detent)
as detent "$authority" --system >"$logs/system.log" 2>&1 &
job=$!
check "the account's --system start founds and serves" ready detent "$authority" --system
pid=$(daemon)
check "it warns: founded authority <cluster> in /var/lib/detent/founded" \
	grep -Eq "founded authority [0-9a-f]{32} in /var/lib/detent/founded$" "$logs/system.log"
founded=/var/lib/detent/founded
want_dirs="detent detent 700"
check "S/founded and S/founded/tls the account's, 0700" \
	test "$(stat -c '%U %G %a' $founded)" = "$want_dirs" -a "$(stat -c '%U %G %a' $founded/tls)" = "$want_dirs"
modes=$(cd $founded && find . -type f -printf '%u %g %m %p\n' | sort | tr '\n' ';')
want=$(printf 'detent detent 600 %s;' ./authority-secrets.json ./detent-authority.json ./managed.json ./producer.json \
	./tls/ca.key ./tls/ca.pem ./tls/node.key ./tls/node.pem)
check "every founded file the account's, 0600, the certificates included ($modes)" test "$modes" = "$want"
check "no S/.founding left" test ! -e /var/lib/detent/.founding
check "/etc/detent entry for entry and byte for byte as before" test "$(tree /etc/detent)" = "$etc_before"
check "/etc/detent root's, 0755" test "$(stat -c '%U %a' /etc/detent)" = "root 755"
token=$(sed -n 's/.*"token": "\([0-9a-f]*\)".*/\1/p' $founded/producer.json)
body=$(sed -n 's/.*"\(cluster\|group\|epoch\)": "\([0-9a-f]*\)".*/"\1":"\2",/p' $founded/producer.json | tr -d '\n')
code=$(as detent curl -s -o /dev/null -w '%{http_code}' --cacert $founded/tls/ca.pem \
	-H "Authorization: Bearer $token" -H 'Content-Type: application/json' \
	--data "{${body}\"expected_generation\":0,\"nonce\":\"00000000000000000000000000000001\"}" https://localhost:8317/open)
check "curl (OpenSSL) as the account verifies the founded leaf and opens a session ($code)" test "$code" = 200
out=$(as detent "$authority" --status --system 2>&1)
check "the account's --status --system finds the founded authority" grep -q "running (pid $pid)" <<<"$out"
out=$(as root "$authority" --status --system 2>/dev/null)
check "root's --status --system: release 1's answer, not reachable" bash -c '[[ $1 == "not reachable: "* ]]' _ "$out"
out=$(as bob HOME=/home/bob "$authority" --status --system 2>/dev/null)
check "a login user's --status --system: release 1's answer, not reachable" bash -c '[[ $1 == "not reachable: "* ]]' _ "$out"
stop "$pid"
wait "$job"
founded_before=$(tree $founded)
as detent "$authority" --system >"$logs/system-again.log" 2>&1 &
job=$!
check "a second --system start runs from S/founded" ready detent "$authority" --system
check "the second start does not found" bash -c '! grep -q "founded authority" "$1"' _ "$logs/system-again.log"
stop "$(daemon)"
wait "$job"
check "S/founded unchanged by the second start" test "$(tree $founded)" = "$founded_before"

echo "== R2 on the provisioning call's descriptor: a planted S"
hold=/srv/holds/alice
as alice HOME=/home/alice XDG_STATE_HOME=/srv/states DETENT_AUTHORITY_HOLD_AT=founding-read \
	DETENT_AUTHORITY_HOLD_FILE=$hold "$twin" --daemonize --port 18317 --runtime-dir /home/alice/run \
	>"$logs/planted.out" 2>"$logs/planted.err" &
pid=$!
for _ in $(seq 600); do [ -e "$hold.reached" ] && break; sleep 0.1; done
check "alice's start held between the table read and the provisioning call" test -e "$hold.reached"
as bob bash -c 'mkdir /srv/states/detent && chmod 0777 /srv/states/detent'
states_before=$(tree /srv/states)
touch "$hold"
wait "$pid"
rc=$?
want="detent-authority: state directory /srv/states/detent is not the caller's own: owned by uid $bob, not $alice"
check "it exits EX_CONFIG naming S and its owner (exit $rc)" test "$rc" = 78
check "its stderr names S and its owner" grep -qxF "$want" "$logs/planted.err"
check "S entry for entry as before" test "$(tree /srv/states)" = "$states_before"

echo "== A user-mode start with only a system main file runs from it, as release 1"
as alice bash -c 'mkdir -m 0700 /home/alice/sys && printf "%s" "{\"credentials\":[{\"token\":\"0123456789abcdef0123456789abcdef\",\"producer\":\"p\",\"namespaces\":[\"*\"]}]}" >/home/alice/sys/secrets.json && chmod 0600 /home/alice/sys/secrets.json'
id=$(printf '%032x' 7)
printf '{"cluster":"%s","group":"%s","epoch":"%s","directory":"/home/alice/sys/store","secrets":"/home/alice/sys/secrets.json"}' \
	"$id" "$id" "$id" >/etc/detent/detent-authority.json && chmod 0644 /etc/detent/detent-authority.json
as alice HOME=/home/alice "$authority" --daemonize --port 18318 --runtime-dir /home/alice/run2 >"$logs/user-system.out" 2>&1
rc=$?
check "alice's start runs from the system main file (exit $rc)" test "$rc" = 0
check "it founds nothing" test ! -e /home/alice/.local/state/detent/founded
pidfile=/home/alice/run2/detent-authority-18318.pid
[ -s "$pidfile" ] && stop "$(cat "$pidfile")"
rm -f /etc/detent/detent-authority.json
exit $status
