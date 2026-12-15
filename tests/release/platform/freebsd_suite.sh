#!/bin/sh
# Runs the whole suite in a FreeBSD guest as ci.yml runs Linux's: an unprivileged user with
# passwordless sudo, in a tree that user owns, on a UFS file system with POSIX.1e ACLs (under CI the
# private-file ACL cases must run). Run as root from the checkout: freebsd_suite.sh [CMAKE_ARG...]
# Needs the packages sudo, lsof, python3, bash, cmake, ninja and git. Failures print `FAIL <what>`.
set -eu
die() { echo "FAIL freebsd_suite $*"; exit 1; }
user=detent-ci
root=/detent-suite
image=/var/tmp/detent-suite.img
id "$user" >/dev/null 2>&1 || pw useradd "$user" -u 2002 -m -d "/home/$user" -s /bin/sh || die "useradd"
mkdir -p /usr/local/etc/sudoers.d
echo "$user ALL=(ALL) NOPASSWD: ALL" >/usr/local/etc/sudoers.d/detent-ci
if ! mount | grep -q " $root "; then
	truncate -s 64g "$image"
	md=$(mdconfig -a -t vnode -f "$image") || die "mdconfig"
	newfs -U "/dev/$md" >/dev/null || die "newfs"
	tunefs -a enable "/dev/$md" >/dev/null || die "tunefs -a enable"
	mkdir -p "$root"
	mount "/dev/$md" "$root" || die "mount"
fi
chmod 0755 "$root"
df -h / "$root"
rm -rf "$root/src"
mkdir "$root/src"
tar -cf - --exclude ./build . | tar -xf - -C "$root/src" || die "copy"
chown -R "$user" "$root/src"
# shellcheck disable=SC2016 # expanded by the user's shell
exec sudo -H -u "$user" env CI=true PATH="$PATH" sh -c '
	set -eu
	cd "$1"
	shift
	start=$(date +%s)
	cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo "$@"
	cmake --build build --parallel 4
	built=$(date +%s)
	status=0
	# FreeBSD runs the append under RLIMIT_FSIZE in the kernel AIO daemon, outside the limit: the
	# FreeBSD row of test_authority_daemon_stop is quest freebsd-storage-policy.
	ctest --test-dir build --output-on-failure --no-tests=error --parallel 4 \
		-E "^test_authority_daemon_stop\$" || status=$?
	echo "freebsd-suite timing: build $(( (built - start) / 60 )) min, ctest $(( ($(date +%s) - built) / 60 )) min"
	exit $status
' freebsd_suite "$root/src" "$@"
