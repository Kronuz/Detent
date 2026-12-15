#!/bin/sh
# Runs as root in the Linux VM: the build tools, the NFSv4 client tools and the foreign user (uid 2001).
set -eu
export DEBIAN_FRONTEND=noninteractive
apt-get update -q
apt-get install -y -q build-essential cmake ninja-build git python3 nfs-common nfs4-acl-tools attr
id 2001 >/dev/null 2>&1 || useradd -u 2001 -M -s /usr/sbin/nologin foreign
