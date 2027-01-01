#!/bin/sh
# Installs the detent RPM on the distribution this runs on and checks it (D11), as EternalTerminal's
# .github/ci/rpm/smoke-test.sh does: each binary's --version, that ldd resolves every library,
# systemd-analyze verify on each unit, a knob read from its default, the account and the
# configuration files, and a clean removal. Prints "FAIL <what>" on the first failed check.
#
# Usage: smoke-test.sh RPM
set -eu

rpm=$1
fail() { echo "FAIL rpm smoke: $*"; exit 1; }
pass() { echo "PASS $*"; }

install_packages() { # PACKAGE...: through this distribution's package manager
	if command -v dnf >/dev/null 2>&1; then
		dnf install -y "$@"
	elif command -v tdnf >/dev/null 2>&1; then
		tdnf install -y "$@"
	elif command -v zypper >/dev/null 2>&1; then
		# 106 (ZYPPER_EXIT_INF_REPOS_SKIPPED): installed, though a repository could not be refreshed.
		zypper --non-interactive install --allow-unsigned-rpm "$@" || [ $? -eq 106 ]
	else
		fail "no supported package manager"
	fi
}

with_retries() { # CMD...: distribution mirrors rate-limit CI runners now and then
	attempt=1
	until "$@"; do
		[ "$attempt" -lt 3 ] || return 1
		attempt=$((attempt + 1))
		sleep 20
	done
}

with_retries install_packages "$rpm" || fail "install of $rpm"
package=$(rpm -q --qf '%{NAME}-%{VERSION}-%{RELEASE}.%{ARCH}' detent) || fail "detent is not installed"
version=$(rpm -q --qf '%{VERSION}' detent)
pass "installed $package"

id detent >/dev/null 2>&1 || fail "the detent account does not exist"
pass "the detent account exists"
[ ! -e /etc/detent/detent-agent.json ] || fail "/etc/detent/detent-agent.json is installed"
[ "$(stat -c '%a %U' /etc/detent)" = "755 root" ] || fail "/etc/detent is not 755 root"
for sample in detent-authority.json.sample detent-relay.json.sample; do
	[ "$(stat -c '%a %U:%G' "/etc/detent/$sample")" = "640 root:detent" ] || fail "$sample is not 640 root:detent"
done
pass "configuration files: $(rpm -qc detent | tr '\n' ' ')"

command -v ldd >/dev/null 2>&1 || fail "ldd is missing: the library check cannot run"
for binary in detent detent-agent detent-authority detent-relay; do
	[ -x "/usr/bin/$binary" ] || fail "/usr/bin/$binary is missing"
	if ldd "/usr/bin/$binary" | grep 'not found'; then fail "/usr/bin/$binary has unresolved libraries"; fi
	pass "ldd resolves every library of /usr/bin/$binary"
done

command -v systemd-analyze >/dev/null 2>&1 || with_retries install_packages systemd || fail "install of systemd"
for unit in detent-agent detent-authority detent-relay; do
	file=/usr/lib/systemd/system/$unit.service
	[ -f "$file" ] || fail "$file is missing"
	grep -q "^ExecStart=/usr/bin/$unit " "$file" || fail "$file does not start /usr/bin/$unit"
	systemd-analyze verify "$file" || fail "systemd-analyze verify $unit.service"
	pass "systemd-analyze verify $unit.service"
done

value=$(/usr/bin/detent get svc:feature --generation-dir /nonexistent/detent --default 7) || fail "detent get exited nonzero"
[ "$value" = 7 ] || fail "detent get read '$value' with no agent, not its default 7"
pass "detent get reads a knob's default with no agent"

for binary in detent detent-agent detent-authority detent-relay; do
	line=$("/usr/bin/$binary" --version) || fail "$binary --version exited nonzero"
	echo "$line" | grep -Eq "^$binary $version \\([0-9a-f]{7,40}\\)\$" ||
		fail "$binary --version printed '$line', not '$binary $version (<commit>)'"
	pass "$line"
done

rpm -e detent || fail "removal"
if rpm -q detent >/dev/null; then fail "detent is still installed"; fi
pass "removed"
