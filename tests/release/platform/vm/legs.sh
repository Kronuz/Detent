#!/bin/bash
# The three NFSv4 ACL legs of release-platforms.yml on this host's own VMs, at the checkout's HEAD:
#   legs.sh
# FreeBSD: ZFS and UFS legs in the guest, then its ZFS export; Linux: the NFSv4 client leg against that export
# (10.0.2.2:18792). Starts both VMs and stops them on exit. Failures print `FAIL <what>`.
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(git -C "$here" rev-parse --show-toplevel)
vm=$here/vm.sh
agent_args='-DCMAKE_BUILD_TYPE=Release -DDETENT_BUILD_TESTS=OFF -DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_MANAGED_AGENT=OFF'
trap '"$vm" linux stop; "$vm" freebsd stop' EXIT
status=0
step() { "$@" || { echo "FAIL legs.sh: $*"; status=1; }; }
# Copies HEAD's tree into the guest's ~/detent and builds detent-agent there.
build() {
	git -C "$root" archive --format=tar HEAD | "$vm" "$1" ssh 'rm -rf detent && mkdir detent && tar -xf - -C detent' &&
		"$vm" "$1" ssh "cd detent && cmake -S . -B build -G Ninja $agent_args >/dev/null && cmake --build build --target detent-agent"
}

"$vm" freebsd start || exit 1
step "$vm" freebsd ssh 'sudo sh -s' <"$here/provision-freebsd.sh"
step build freebsd
for fs in zfs ufs; do
	step "$vm" freebsd ssh "cd detent && sudo sh tests/release/platform/freebsd_fs.sh $fs && sudo sh tests/release/platform/acl_leg.sh freebsd-$fs /detent-$fs \$PWD/build/src/detent-agent"
done
step "$vm" freebsd ssh 'cd detent && sudo sh tests/release/platform/freebsd_fs.sh export'

"$vm" linux start || exit 1
step "$vm" linux ssh 'sudo sh -s' <"$here/provision-linux.sh"
step build linux
step "$vm" linux ssh 'sudo mkdir -p /mnt/detent-nfs4 && sudo mount -t nfs4 -o port=18792,proto=tcp 10.0.2.2:/detent-zfs /mnt/detent-nfs4 && grep " /mnt/detent-nfs4 " /proc/mounts'
step "$vm" linux ssh 'cd detent && sudo sh tests/release/platform/acl_leg.sh linux-nfs4 /mnt/detent-nfs4 $PWD/build/src/detent-agent'
step "$vm" linux ssh 'sudo umount /mnt/detent-nfs4'
exit $status
