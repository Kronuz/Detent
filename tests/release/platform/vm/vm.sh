#!/bin/bash
# Detent's own throwaway VMs for the release legs hosted runners cannot run, and for local reruns:
#   vm.sh {linux|freebsd} {start|stop|status|ssh [CMD...]}
# Ubuntu 24.04 and FreeBSD 14.5 cloud images (amd64) under qemu, an overlay per start, a cloud-init seed from seed/,
# user `detent` with passwordless sudo. State lives in ${DETENT_VM_DIR:-$HOME/.cache/detent-vm}. Ports (127.0.0.1):
# 18790 Linux ssh, 18791 FreeBSD ssh, 18792 FreeBSD NFS (2049; the Linux guest reaches it at 10.0.2.2:18792).
# Whoever starts a VM stops it. Failures print `FAIL <what>`.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
state=${DETENT_VM_DIR:-$HOME/.cache/detent-vm}
die() { echo "FAIL vm.sh: $*" >&2; exit 1; }
(($# >= 2)) || die "usage: vm.sh {linux|freebsd} {start|stop|status|ssh [CMD...]}"
os=$1 command=$2
shift 2
case $(uname -m) in x86_64 | amd64) ;; *) die "amd64 hosts only" ;; esac
case $os in
linux)
	port=18790 forward=
	image_url=https://cloud-images.ubuntu.com/releases/noble/release/ubuntu-24.04-server-cloudimg-amd64.img
	sums_url=https://cloud-images.ubuntu.com/releases/noble/release/SHA256SUMS
	image=$state/ubuntu-24.04-amd64.img
	;;
freebsd)
	port=18791 forward=,hostfwd=tcp:127.0.0.1:18792-:2049
	image_url=https://download.freebsd.org/releases/VM-IMAGES/14.5-RELEASE/amd64/Latest/FreeBSD-14.5-RELEASE-amd64-BASIC-CLOUDINIT-ufs.qcow2.xz
	sums_url=https://download.freebsd.org/releases/VM-IMAGES/14.5-RELEASE/amd64/Latest/CHECKSUM.SHA256
	image=$state/freebsd-14.5-amd64.qcow2
	;;
*) die "unknown OS $os" ;;
esac
dir=$state/$os
key=$state/id_ed25519

vm_ssh() {
	ssh -i "$key" -p "$port" -o UserKnownHostsFile="$dir/known_hosts" -o StrictHostKeyChecking=accept-new \
		-o ConnectTimeout=5 -o BatchMode=yes -o LogLevel=ERROR detent@127.0.0.1 "$@"
}
running() { [[ -f $dir/qemu.pid ]] && kill -0 "$(cat "$dir/qemu.pid")" 2>/dev/null; }

fetch_image() {
	[[ -f $image ]] && return
	local name download=$image.download
	name=$(basename "$image_url")
	curl -fL --retry 3 -o "$download" "$image_url" || die "download $image_url"
	local sum
	sum=$(curl -fsSL "$sums_url" | awk -v n="$name" 'index($0, n) { for (i = 1; i <= NF; i++) if ($i ~ /^[0-9a-f]{64}$/) print $i }')
	[[ -n $sum ]] || die "no checksum for $name"
	[[ $(shasum -a 256 "$download" | cut -d' ' -f1) == "$sum" ]] || die "checksum of $name"
	if [[ $name == *.xz ]]; then xz -dc "$download" >"$image.part" && rm "$download"; else mv "$download" "$image.part"; fi
	mv "$image.part" "$image"
}
make_seed() {
	local seed=$dir/seed
	rm -rf "$seed" "$dir/seed.iso" && mkdir -p "$seed"
	sed "s|@SSH_KEY@|$(cat "$key.pub")|" "$here/seed/$os-user-data" >"$seed/user-data"
	printf 'instance-id: detent-%s-%s\nlocal-hostname: detent-%s\n' "$os" "$(date +%s)" "$os" >"$seed/meta-data"
	if command -v hdiutil >/dev/null; then
		hdiutil makehybrid -quiet -o "$dir/seed.iso" -iso -joliet -default-volume-name cidata "$seed"
	elif command -v xorriso >/dev/null; then
		xorriso -as mkisofs -quiet -o "$dir/seed.iso" -V cidata -J -r "$seed"
	elif command -v genisoimage >/dev/null; then
		genisoimage -quiet -o "$dir/seed.iso" -V cidata -J -r "$seed"
	else
		die "no hdiutil, xorriso or genisoimage for the seed"
	fi
}
start() {
	running && die "$os is already running (pid $(cat "$dir/qemu.pid"))"
	mkdir -p "$dir"
	[[ -f $key ]] || ssh-keygen -q -t ed25519 -N '' -f "$key"
	fetch_image
	rm -f "$dir/overlay.qcow2" "$dir/known_hosts" "$dir/console.log"
	qemu-img create -q -f qcow2 -F qcow2 -b "$image" "$dir/overlay.qcow2" 24G
	make_seed
	local accel=tcg cpu=max
	if [[ $(uname -s) == Darwin ]]; then accel=hvf cpu=host; elif [[ -w /dev/kvm ]]; then accel=kvm cpu=host; fi
	qemu-system-x86_64 -accel "$accel" -cpu "$cpu" -smp "${DETENT_VM_CPUS:-4}" -m "${DETENT_VM_MEMORY:-4096}" \
		-drive "file=$dir/overlay.qcow2,if=virtio" -drive "file=$dir/seed.iso,media=cdrom,readonly=on" \
		-netdev "user,id=net0,hostfwd=tcp:127.0.0.1:$port-:22$forward" -device virtio-net-pci,netdev=net0 \
		-display none -serial "file:$dir/console.log" -monitor none -daemonize -pidfile "$dir/qemu.pid" ||
		die "qemu did not start"
	for _ in $(seq 120); do vm_ssh sudo -n true 2>/dev/null && break; sleep 5; done
	vm_ssh sudo -n true || die "$os: no ssh with sudo after 10 minutes (console: $dir/console.log)"
	[[ $os == linux ]] && vm_ssh sudo cloud-init status --wait >/dev/null
	echo "$os up: ssh port $port"
}
stop() {
	running || return 0
	vm_ssh sudo -n poweroff >/dev/null 2>&1 || true
	for _ in $(seq 30); do running || break; sleep 2; done
	running && kill "$(cat "$dir/qemu.pid")" 2>/dev/null
	rm -f "$dir/qemu.pid" "$dir/overlay.qcow2"
	echo "$os stopped"
}
case $command in
start) start ;;
stop) stop ;;
status) if running && vm_ssh true 2>/dev/null; then echo "$os running"; else echo "$os stopped"; exit 1; fi ;;
ssh) running || die "$os is not running"; vm_ssh "$@" ;;
*) die "unknown command $command" ;;
esac
