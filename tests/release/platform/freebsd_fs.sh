#!/bin/sh
# Prepares a FreeBSD guest's NFSv4-ACL file systems for acl_leg.sh. Run as root:
#   freebsd_fs.sh zfs     a ZFS pool on a file, aclmode=passthrough, at /detent-zfs
#   freebsd_fs.sh ufs     a UFS file system on an md device with NFSv4 ACLs, at /detent-ufs
#   freebsd_fs.sh export  zfs, then /detent-zfs exported over NFSv4 (port 2049) with root mapped to root
# Each also adds the foreign user, uid 2001. Failures print `FAIL <what>`.
set -eu
die() { echo "FAIL freebsd_fs $*"; exit 1; }
id 2001 >/dev/null 2>&1 || pw useradd foreign -u 2001 -d /nonexistent -s /usr/sbin/nologin || die "useradd"

zfs_fs() {
	zfs list detent >/dev/null 2>&1 && return
	kldload -n zfs || die "kldload zfs"
	truncate -s 512m /var/tmp/detent-zfs.img
	zpool create -m /detent-zfs detent /var/tmp/detent-zfs.img || die "zpool create"
	zfs set aclmode=passthrough detent && zfs set aclinherit=passthrough detent || die "zfs set"
	chmod 0755 /detent-zfs
	zfs get -H aclmode,aclinherit detent
}
ufs_fs() {
	mount | grep ' /detent-ufs ' >/dev/null && return
	md=$(mdconfig -a -t swap -s 256m) || die "mdconfig"
	newfs -U "/dev/$md" >/dev/null || die "newfs"
	tunefs -N enable "/dev/$md" || die "tunefs -N enable"
	mkdir -p /detent-ufs
	mount -o nfsv4acls "/dev/$md" /detent-ufs || die "mount"
	chmod 0755 /detent-ufs
	mount | grep ' /detent-ufs '
}
nfs_export() {
	zfs_fs
	printf 'V4: / -sec=sys\n/detent-zfs -maproot=root\n' >/etc/exports
	# Numeric owner strings both ways, as a Linux sec=sys client sends them.
	sysctl vfs.nfsd.enable_stringtouid=1 vfs.nfs.enable_uidtostring=1
	sysrc rpcbind_enable=YES mountd_enable=YES nfs_server_enable=YES nfsv4_server_enable=YES nfsuserd_enable=YES
	for service in rpcbind nfsuserd mountd nfsd; do
		service "$service" status >/dev/null 2>&1 || service "$service" start || die "service $service"
	done
	showmount -e localhost || true
	sockstat -4l -p 2049 | grep nfsd >/dev/null || die "nfsd does not listen on 2049"
}
case ${1:-} in
zfs) zfs_fs ;;
ufs) ufs_fs ;;
export) nfs_export ;;
*) die "usage: freebsd_fs.sh zfs|ufs|export" ;;
esac
