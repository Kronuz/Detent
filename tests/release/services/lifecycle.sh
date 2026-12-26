#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# One service leg: a daemon's template under its service manager, run as root on a throwaway host
# (a hosted runner or VM). It installs the repository's template unchanged, provisions the account,
# directories and configuration as docs/SERVICES.md says, and asserts start, ready, --status, the
# directories, SIGTERM stop and restart; the agent's legs also assert its memory-lock limit and its
# residency within the default cap (D7). The agent's legs end with system founding: no operator file,
# the authority founds S/founded, the agent starts from it, and the account's `detent set` publishes.
#   lifecycle.sh MANAGER LEG
#     MANAGER: systemd | launchd | rcd
#     LEG:     agent | authority | relay, or prepare-runtime (launchd)
# The binaries are installed in /usr/local/bin, the prefix the templates name.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repository=$(cd "$here/../../.." && pwd)
. "$here/lib.sh"
manager=${1:?usage: lifecycle.sh MANAGER LEG}
leg=${2:?usage: lifecycle.sh MANAGER LEG}
LEG="$manager $leg"
[ "$(id -u)" = 0 ] || [ -n "${LIFECYCLE_SOURCE_ONLY:-}" ] || fail "setup: run as root"
AS_ROOT=1
BIN=/usr/local/bin
DETENT=$BIN/detent
PORT=8317
RELAY_PORT=8318

case $manager in
systemd)
	ACCOUNT=detent CONFIG=/etc/detent RUNTIME=/run/detent STATE=/var/lib/detent
	AGENT_STATE=/var/lib/detent-agent RELAY_STATE=/var/lib/detent-relay LOGS=
	;;
launchd)
	ACCOUNT=_detent CONFIG="/Library/Application Support/Detent" RUNTIME=/var/run/detent STATE=/var/db/detent
	AGENT_STATE=/var/db/detent-agent RELAY_STATE=/var/db/detent-relay LOGS=/var/log/detent
	;;
rcd)
	ACCOUNT=detent CONFIG=/usr/local/etc/detent RUNTIME=/var/run/detent STATE=/var/db/detent
	AGENT_STATE=/var/db/detent-agent RELAY_STATE=/var/db/detent-relay LOGS=/var/log/detent
	;;
*) fail "setup: unknown manager $manager" ;;
esac
RELAY_RUNTIME=$RUNTIME/relay
TLS=$CONFIG/tls

# --- Service manager adapters: install, start, stop, the daemon's pid, and what SIGTERM leaves. ---

unit() { # DAEMON: the template's name under this manager
	case $manager in
	systemd) printf 'detent-%s' "$1" ;;
	launchd) if [ "$1" = prepare-runtime ]; then printf 'org.detent.prepare-runtime'; else printf 'org.detent.detent-%s' "$1"; fi ;;
	rcd) printf 'detent_%s' "$1" ;;
	esac
}

create_account() {
	case $manager in
	systemd)
		id "$ACCOUNT" >/dev/null 2>&1 || useradd --system --user-group --no-create-home --home-dir /nonexistent \
			--shell /usr/sbin/nologin "$ACCOUNT"
		;;
	launchd)
		if ! dscl . -read "/Users/$ACCOUNT" >/dev/null 2>&1; then
			local id=300
			while dscl . -search /Users UniqueID "$id" | grep . >/dev/null || dscl . -search /Groups PrimaryGroupID "$id" | grep . >/dev/null; do
				id=$((id + 1))
			done
			dscl . -create "/Groups/$ACCOUNT" PrimaryGroupID "$id"
			dscl . -create "/Groups/$ACCOUNT" RealName "Detent"
			dscl . -create "/Users/$ACCOUNT" UniqueID "$id"
			dscl . -create "/Users/$ACCOUNT" PrimaryGroupID "$id"
			dscl . -create "/Users/$ACCOUNT" UserShell /usr/bin/false
			dscl . -create "/Users/$ACCOUNT" NFSHomeDirectory /var/empty
			dscl . -create "/Users/$ACCOUNT" RealName "Detent"
			dscl . -create "/Users/$ACCOUNT" IsHidden 1
		fi
		;;
	rcd)
		pw groupshow "$ACCOUNT" >/dev/null 2>&1 || pw groupadd "$ACCOUNT"
		id "$ACCOUNT" >/dev/null 2>&1 || pw useradd "$ACCOUNT" -g "$ACCOUNT" -d /nonexistent -s /usr/sbin/nologin -c Detent
		;;
	esac
	pass "account $ACCOUNT exists"
}

install_templates() {
	local name
	case $manager in
	systemd)
		for name in agent authority relay; do
			install -m 0644 "$repository/packaging/systemd/detent-$name.service" /etc/systemd/system/
		done
		systemctl daemon-reload
		for name in agent authority relay; do
			systemd-analyze verify "/etc/systemd/system/detent-$name.service" ||
				fail "systemd-analyze verify detent-$name.service"
		done
		pass "units installed; systemd-analyze verify passes each"
		;;
	launchd)
		# org.detent.prepare-runtime makes RUNTIME, STATE and AGENT_STATE; the operator the rest.
		install -d -o "$ACCOUNT" -g "$ACCOUNT" -m 0700 "$RELAY_STATE"
		install -d -o "$ACCOUNT" -g "$ACCOUNT" -m 0750 "$LOGS"
		for name in agent authority relay; do
			install -o root -g wheel -m 0644 "$repository/packaging/launchd/org.detent.detent-$name.plist" /Library/LaunchDaemons/
		done
		install -o root -g wheel -m 0644 "$repository/packaging/launchd/org.detent.prepare-runtime.plist" /Library/LaunchDaemons/
		for name in /Library/LaunchDaemons/org.detent.*.plist; do plutil -lint "$name" >/dev/null || fail "plutil -lint $name"; done
		pass "plists installed; plutil -lint passes each"
		;;
	rcd)
		for name in agent authority relay; do
			install -o root -g wheel -m 0755 "$repository/packaging/rc.d/detent_$name" /usr/local/etc/rc.d/
			sysrc "detent_${name}_enable=YES" >/dev/null
		done
		pass "rc.d scripts installed and enabled"
		;;
	esac
}

start() { # DAEMON
	case $manager in
	systemd) systemctl start "$(unit "$1")" ;;
	launchd) launchctl bootstrap system "/Library/LaunchDaemons/$(unit "$1").plist" ;;
	rcd) service "$(unit "$1")" start ;;
	esac || fail "$1: the manager's start failed"
}

stop() { # DAEMON: the manager's stop, which sends SIGTERM
	case $manager in
	systemd) systemctl stop "$(unit "$1")" ;;
	launchd) launchctl bootout "system/$(unit "$1")" ;;
	rcd) service "$(unit "$1")" stop ;;
	esac || fail "$1: the manager's stop failed"
}

daemon_log_file() { # DAEMON: its log under this manager (systemd: the journal)
	case $manager.$1 in
	launchd.agent) printf '%s/detent-agent.log' "$LOGS" ;;
	rcd.agent) printf '%s/agent.log' "$LOGS" ;;
	*.authority) printf '%s/detent-authority.log' "$LOGS" ;;
	*.relay) printf '%s/relay.log' "$LOGS" ;;
	esac
}

log_mark() { # DAEMON: its log size in bytes, where the lines written from now on begin
	local size=0
	[ "$manager" = systemd ] || [ ! -f "$(daemon_log_file "$1")" ] || size=$(wc -c <"$(daemon_log_file "$1")")
	printf '%s' $((size))
}

daemon_log() { # DAEMON PID MARK: what the process PID logged (past byte MARK of a log file)
	case $manager in
	systemd) journalctl --no-pager -o cat _PID="$2" ;;
	*) tail -c +$(($3 + 1)) "$(daemon_log_file "$1")" ;;
	esac
}

drain_line() { # DAEMON: the line it logs once its shutdown ran
	case $1 in
	agent) printf 'detent-agent: managed delivery drained' ;;
	authority) printf 'detent-authority: shutting down' ;;
	relay) printf 'detent-relay: drained' ;;
	esac
}

logged_drain() { daemon_log "$1" "$2" "$3" | grep -qF "$(drain_line "$1")"; } # DAEMON PID MARK

# A daemon that died of SIGTERM's default action exits as fast as one that drained, under every
# manager: the proof is the daemon's own line.
check_drained() { # DAEMON PID MARK
	wait_until 10 "$1: pid $2 logs '$(drain_line "$1")' after SIGTERM" logged_drain "$1" "$2" "$3"
	pass "$1: pid $2 logged '$(drain_line "$1")'"
}

rcd_supervisor() { # DAEMON: the daemon(8) supervisor's pidfile
	case $1 in
	agent) printf '%s/agent-supervisor.pid' "$RUNTIME" ;;
	authority) printf '%s/detent-authority-supervisor.pid' "$RUNTIME" ;;
	relay) printf '%s/supervisor.pid' "$RELAY_RUNTIME" ;;
	esac
}

pid_of() { # DAEMON: the daemon's own pid, empty when it is not running
	local pid=
	case $manager in
	systemd) pid=$(systemctl show -p MainPID --value "$(unit "$1")") ;;
	launchd) pid=$(launchctl print "system/$(unit "$1")" 2>/dev/null | awk '$1 == "pid" && $2 == "=" {print $3; exit}') ;;
	rcd)
		local supervisor
		supervisor=$(cat "$(rcd_supervisor "$1")" 2>/dev/null) || true
		[ -z "$supervisor" ] || pid=$(pgrep -P "$supervisor" 2>/dev/null | head -n 1) || true
		;;
	esac
	[ "$pid" = 0 ] && pid=
	printf '%s' "$pid"
}

running() { [ -n "$(pid_of "$1")" ]; } # DAEMON

new_pid() { # DAEMON OLD: the daemon runs with a pid other than OLD
	local pid
	pid=$(pid_of "$1")
	[ -n "$pid" ] && [ "$pid" != "$2" ]
}

# SIGTERM to the daemon itself: it exits within its drain bound, cleanly, and the manager does what
# the template says (systemd: stays stopped, Restart=on-failure; launchd: KeepAlive starts it again;
# rc.d: daemon -r starts it again).
sigterm() { # DAEMON
	local pid mark
	pid=$(pid_of "$1")
	[ -n "$pid" ] || fail "$1: not running before SIGTERM"
	mark=$(log_mark "$1")
	kill -TERM "$pid"
	wait_until "$STOP_SECONDS" "$1: pid $pid exits after SIGTERM" gone "$pid"
	check_drained "$1" "$pid" "$mark"
	case $manager in
	systemd)
		local state
		wait_until 10 "$1: unit inactive after SIGTERM" sh -c "[ \"\$(systemctl show -p ActiveState --value $(unit "$1"))\" = inactive ]"
		state=$(systemctl show -p Result -p ExecMainCode -p ExecMainStatus "$(unit "$1")" | tr '\n' ' ')
		case $state in
		*Result=success*) ;;
		*) fail "$1: SIGTERM left $state" ;;
		esac
		pass "$1: SIGTERM stopped pid $pid cleanly ($state); the unit stays stopped"
		start "$1"
		;;
	launchd)
		wait_until 30 "$1: launchd starts it again after SIGTERM" new_pid "$1" "$pid"
		launchctl print "system/$(unit "$1")" | grep 'last exit code = 0' >/dev/null ||
			fail "$1: SIGTERM exit: $(launchctl print "system/$(unit "$1")" | grep -i 'last exit')"
		pass "$1: SIGTERM stopped pid $pid with exit code 0; KeepAlive started pid $(pid_of "$1")"
		;;
	rcd)
		wait_until 30 "$1: daemon(8) starts it again after SIGTERM" new_pid "$1" "$pid"
		pass "$1: SIGTERM stopped pid $pid; daemon -r started pid $(pid_of "$1")"
		;;
	esac
}

# --- What each daemon needs: configuration, readiness and its status command. ---

provision() {
	create_account
	# A throwaway host: each leg starts from no configuration and no state.
	rm -rf "$CONFIG" "$STATE" "$AGENT_STATE" "$RELAY_STATE"
	mkdir -p "$CONFIG"
	chmod 0755 "$CONFIG"
	make_certificates "$TLS"
	write_authority_config "$CONFIG" "$STATE" "$TLS" "$PORT"
	write_agent_config "$CONFIG" "$TLS" "$PORT"
	write_relay_config "$CONFIG" "$RELAY_STATE" "$TLS" "$PORT" "$RELAY_PORT"
	install_templates
}

status() { # DAEMON: runs its --status
	case $1 in
	agent) "$BIN/detent-agent" --status --system ;;
	authority) "$BIN/detent-authority" --status --system ;;
	relay) "$BIN/detent-relay" --status --system --runtime-dir "$RELAY_RUNTIME" ;;
	esac
}

check_status() { # DAEMON: --status exits 0 and names the manager's pid
	local out pid
	pid=$(pid_of "$1")
	out=$(status "$1" 2>&1) || fail "$1: --status exited nonzero: $out"
	grep -q "^running (pid $pid)" <<<"$out" || fail "$1: --status does not name pid $pid: $out"
	case $1 in
	agent) grep -q "durable revision=[0-9]* knob_count=1 namespace=$NAMESPACE" <<<"$out" || fail "agent: --status: $out" ;;
	*) grep -q '"ready":true' <<<"$out" || fail "$1: --status: $out" ;;
	esac
	pass "$1: --status exits 0, names pid $pid and reports $( [ "$1" = agent ] && echo 'the durable revision' || echo ready)"
}

check_stopped_status() { # DAEMON: --status no longer reports it running
	local out
	if out=$(status "$1" 2>&1) && grep -q '^running' <<<"$out"; then fail "$1: --status after the stop: $out"; fi
	pass "$1: --status reports it stopped"
}

ready() { # DAEMON VALUE: the daemon is ready (the agent delivers KNOB=VALUE)
	case $1 in
	authority) health_ready "$PORT" ;;
	relay) health_ready "$RELAY_PORT" ;;
	agent) reads "$2" --system ;;
	esac
}

value=41
await_ready() { # DAEMON: publishes the next value where it proves delivery, then waits for ready
	value=$((value + 1))
	[ "$1" = authority ] || publish "$CONFIG" "$PORT" "$value"
	wait_until "$READY_SECONDS" "$1: ready" ready "$1" "$value"
	if [ "$1" = authority ]; then
		# A restarted authority still holds what it acknowledged before.
		[ "$value" = 42 ] || authority_reads "$CONFIG" "$PORT" "$((value - 1))" ||
			fail "authority: the read of $KNOB is not $((value - 1)), the value it acknowledged before the restart"
		publish "$CONFIG" "$PORT" "$value"
		authority_reads "$CONFIG" "$PORT" "$value" || fail "authority: the read of $KNOB is not $value"
	fi
	pass "$1: ready under $manager (pid $(pid_of "$1"))$( [ "$1" = relay ] || echo ", $KNOB=$value")"
}

check_directories() { # DAEMON
	case $1 in
	authority)
		check_path "$RUNTIME" 755 "$ACCOUNT"
		check_path "$STATE" 700 "$ACCOUNT"
		check_path "$STATE/authority" 700 "$ACCOUNT"
		;;
	agent)
		check_path "$RUNTIME" 755 "$ACCOUNT"
		check_path "$RUNTIME/agent.pid" 644 "$ACCOUNT"
		check_path "$AGENT_STATE" 755 "$ACCOUNT"
		;;
	relay)
		check_path "$RELAY_RUNTIME" 755 "$ACCOUNT"
		check_path "$RELAY_STATE" 700 "$ACCOUNT"
		check_path "$RELAY_STATE/mirror" 700 "$ACCOUNT"
		;;
	esac
	[ -z "$LOGS" ] || check_path "$LOGS" 750 "$ACCOUNT"
}

# The agent's store is created once, at installation, by a run with --initialize-managed (USAGE.md);
# every start under the manager opens it.
initialize_agent_store() {
	local pid status=0
	install -d -o "$ACCOUNT" -g "$ACCOUNT" -m 0755 "$AGENT_STATE"
	# shellcheck disable=SC2024 # the log is root's, written by this shell
	sudo -u "$ACCOUNT" "$BIN/detent-agent" --system --initialize-managed >"$CONFIG/initialize.log" 2>&1 &
	pid=$!
	value=$((value + 1))
	publish "$CONFIG" "$PORT" "$value"
	wait_until "$READY_SECONDS" "agent: the initializing run delivers $KNOB=$value" reads "$value" --system
	# A stop before the agent announces ready is a failed start (exit 1); wait for the announcement.
	wait_until "$READY_SECONDS" "agent: the initializing run announces ready" \
		grep -q 'managed local store ready' "$CONFIG/initialize.log"
	kill -TERM "$pid"
	wait "$pid" || status=$?
	[ "$status" = 0 ] || fail "agent: the initializing run exited $status: $(cat "$CONFIG/initialize.log")"
	pass "agent: store initialized at $AGENT_STATE"
}

# The daemons' runtime directories nest (/run/detent, /run/detent/relay): one daemon's stop must keep
# every other's files. Each stop is checked against the other running daemon's pid file and status.
pid_file() { # DAEMON
	case $1 in
	agent) printf '%s/agent.pid' "$RUNTIME" ;;
	authority) printf '%s/detent-authority-%s.pid' "$RUNTIME" "$PORT" ;;
	relay) printf '%s/relay.pid' "$RELAY_RUNTIME" ;;
	esac
}

keeps() { # STOPPED KEPT: KEPT's pid file and status survive STOPPED's stop
	stop "$1"
	[ -f "$(pid_file "$2")" ] || fail "runtime: $1's stop removed $2's $(pid_file "$2")"
	check_status "$2"
	pass "runtime: $1's stop kept $2's runtime files"
	start "$1"
	await_ready "$1"
}

shared_runtime() { # DAEMON: running beside the authority
	keeps authority "$1"
	keeps "$1" authority
	await_ready "$1"
}

# --- The legs. ---

prepared() { test -d "$RUNTIME" && test -d "$STATE" && test -d "$AGENT_STATE"; } # prepare-runtime's three
is_path() { [ "$(mode_owner "$1" 2>/dev/null)" = "$2 $3" ]; } # PATH MODE OWNER
check_prepared() { # each of prepare-runtime's directories, the account's at its mode
	check_path "$RUNTIME" 755 "$ACCOUNT"
	check_path "$STATE" 700 "$ACCOUNT"
	check_path "$AGENT_STATE" 755 "$ACCOUNT"
}

prepare_runtime_leg() { # launchd: the root job that makes /var/run/detent, /var/db/detent and /var/db/detent-agent
	install_templates
	rm -rf "$RUNTIME" "$STATE" "$AGENT_STATE"
	start prepare-runtime
	wait_until 30 "prepare-runtime: creates $RUNTIME, $STATE and $AGENT_STATE" prepared
	check_prepared
	wait_until 30 "prepare-runtime: exits 0" sh -c "launchctl print system/$(unit prepare-runtime) | grep -q 'last exit code = 0'"
	pass "prepare-runtime: ran once and exited 0"
	rm -rf "$RUNTIME" "$STATE" "$AGENT_STATE"
	launchctl kickstart "system/$(unit prepare-runtime)" || fail "prepare-runtime: kickstart failed"
	wait_until 30 "prepare-runtime: recreates its directories after kickstart" prepared
	check_prepared
	# Over directories root's at 0777, it resets owner and mode.
	install -d -o root -g wheel -m 0777 "$RUNTIME" "$STATE" "$AGENT_STATE"
	launchctl kickstart "system/$(unit prepare-runtime)" || fail "prepare-runtime: kickstart failed"
	wait_until 30 "prepare-runtime: resets $STATE to the account's" is_path "$STATE" 700 "$ACCOUNT"
	check_prepared
	stop prepare-runtime
	pass "prepare-runtime: restarted, recreated and reset its directories, and unloaded"
}

check_agent_limits() { # MARK: the running agent's memory-lock limit and its residency within the cap (D7)
	local pid
	pid=$(pid_of agent)
	check_memlock "$pid"
	check_residency daemon_log agent "$pid" "$1"
}

restarted_by_manager() { # DAEMON: started again on its state, with its directories as before
	start "$1"
	await_ready "$1"
	check_status "$1"
	check_directories "$1"
	pass "$1: restarted by the manager on its state"
}

# SIGKILL: the manager restarts it, and CRASH_MARK, taken once the killed pid is gone, begins the
# lines only the new process wrote.
crash_restart() { # DAEMON
	local pid
	pid=$(pid_of "$1")
	kill -KILL "$pid"
	wait_until "$STOP_SECONDS" "$1: pid $pid exits after SIGKILL" gone "$pid"
	CRASH_MARK=$(log_mark "$1")
	wait_until 30 "$1: the manager restarts it after SIGKILL" new_pid "$1" "$pid"
	await_ready "$1"
	check_status "$1"
	check_directories "$1"
	pass "$1: the manager restarted it after a crash (pid $pid -> $(pid_of "$1"))"
}

daemon_leg() { # DAEMON
	local daemon=$1 pid mark
	provision
	if [ "$manager" = launchd ]; then
		start prepare-runtime
		wait_until 30 "prepare-runtime: creates its directories" prepared
	fi
	if [ "$daemon" != authority ]; then
		start authority
		await_ready authority
	fi
	[ "$daemon" != agent ] || initialize_agent_store

	mark=$(log_mark "$daemon")
	start "$daemon"
	await_ready "$daemon"
	check_status "$daemon"
	check_directories "$daemon"
	[ "$daemon" != agent ] || check_agent_limits "$mark"

	sigterm "$daemon"
	await_ready "$daemon"
	check_status "$daemon"

	pid=$(pid_of "$daemon")
	stop "$daemon"
	wait_until "$STOP_SECONDS" "$daemon: pid $pid exits after the manager's stop" gone "$pid"
	running "$daemon" && fail "$daemon: still running after the manager's stop"
	check_stopped_status "$daemon"
	if [ "$daemon" = agent ]; then
		reads "$value" --system || fail "agent: stopped, the durable generation does not read $value"
		pass "agent: stopped, detent get still reads $value from the durable generation"
	fi
	pass "$daemon: the manager's stop ended pid $pid"

	restarted_by_manager "$daemon"
	crash_restart "$daemon"
	[ "$daemon" != agent ] || check_agent_limits "$CRASH_MARK"

	[ "$daemon" = authority ] || shared_runtime "$daemon"

	stop "$daemon"
	[ "$daemon" = authority ] || stop authority
	check_version "$BIN/detent-$daemon" "detent-$daemon"
	[ "$daemon" != agent ] || check_version "$DETENT" detent
	[ "$daemon" != agent ] || founding_phase
	pass "$manager $daemon leg"
}

# --- System founding (docs/design/quickstart-zero-config.md "System founding"). ---

as_account() { (cd / && sudo -u "$ACCOUNT" "$@"); } # CMD...: CMD as the account, from a directory it may read
config_tree() { # C, entry by entry: path, mode and owner
	local entry
	find "$CONFIG" | sort | while IFS= read -r entry; do printf '%s %s\n' "$entry" "$(mode_owner "$entry")"; done
}
founded_ready() { as_account "$BIN/detent-authority" --status --system 2>/dev/null | grep -q '"ready":true'; }
reads_as() { # USER VALUE: USER's `detent get search:max_results --system` prints VALUE
	[ "$(cd / && sudo -u "$1" "$DETENT" get search:max_results --system 2>/dev/null)" = "$2" ]
}
account_sets() { # VALUE: the account's `detent set --system`, with the founded credential
	local out
	out=$(as_account "$DETENT" set search:max_results "{\"default\":$1}" --system 2>&1) ||
		fail "founding: the account's detent set --system exited $?: $out"
	pass "founding: the account's detent set search:max_results --system publishes $1"
	wait_until "$READY_SECONDS" "founding: root's detent get --system reads $1" reads_as root "$1"
	wait_until "$READY_SECONDS" "founding: nobody's detent get --system reads $1" reads_as nobody "$1"
	pass "founding: root's and nobody's detent get search:max_results --system print $1"
}

# A first boot: C holds no operator file, both services start at once (the agent first, so it waits
# out the founding), the authority founds S/founded as the account, and the agent reads its
# managed.json. A restart runs from what it founded, and C stays as it was.
founding_phase() {
	local founded=$STATE/founded before sum out
	rm -rf "$CONFIG" "$STATE" "$AGENT_STATE"
	install -d -m 0755 "$CONFIG"
	before=$(config_tree)
	if [ "$manager" = launchd ]; then
		rm -rf "$RUNTIME"
		launchctl kickstart "system/$(unit prepare-runtime)" || fail "founding: prepare-runtime's kickstart failed"
		wait_until 30 "founding: prepare-runtime creates its directories" prepared
		check_prepared
	fi
	start agent
	start authority
	wait_until "$READY_SECONDS" "founding: the authority founds $founded/managed.json" test -f "$founded/managed.json"
	wait_until "$READY_SECONDS" "founding: the account's detent-authority --status --system reports ready" founded_ready
	check_path "$STATE" 700 "$ACCOUNT"
	check_path "$founded" 700 "$ACCOUNT"
	check_path "$founded/managed.json" 600 "$ACCOUNT"
	check_path "$founded/producer.json" 600 "$ACCOUNT"
	account_sets 25
	out=$("$BIN/detent-agent" --status --system 2>&1) || fail "founding: the agent's --status: $out"
	grep -q '^durable revision=[1-9]' <<<"$out" || fail "founding: the agent's --status: $out"
	check_path "$AGENT_STATE" 755 "$ACCOUNT"
	pass "founding: the agent runs from $founded/managed.json with no detent-agent.json"

	sum=$(cksum <"$founded/managed.json")
	stop agent
	stop authority
	start authority
	start agent
	wait_until "$READY_SECONDS" "founding: the restarted authority reports ready" founded_ready
	[ "$(cksum <"$founded/managed.json")" = "$sum" ] || fail "founding: the restart founded again"
	wait_until "$READY_SECONDS" "founding: the restarted agent reads 25" reads_as root 25
	account_sets 26
	pass "founding: a restart runs from S/founded as founded"

	[ "$(config_tree)" = "$before" ] || fail "founding: $CONFIG changed: $(config_tree)"
	[ -z "$(find "$CONFIG" -user "$ACCOUNT")" ] || fail "founding: $CONFIG holds the account's files"
	pass "founding: $CONFIG entry for entry as before, nothing in it the account's"
	stop agent
	stop authority
}

[ -z "${LIFECYCLE_SOURCE_ONLY:-}" ] || return 0 # lifecycle_checks_test.sh sources the functions
case $leg in
prepare-runtime) [ "$manager" = launchd ] || fail "setup: prepare-runtime is launchd's"; create_account; prepare_runtime_leg ;;
agent | authority | relay) daemon_leg "$leg" ;;
*) fail "setup: unknown leg $leg" ;;
esac
