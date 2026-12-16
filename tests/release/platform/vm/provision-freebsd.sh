#!/bin/sh
# Runs as root in the FreeBSD VM: the build tools and the suite's interpreters; freebsd_fs.sh adds the file systems.
set -eu
env ASSUME_ALWAYS_YES=yes pkg install -y cmake git ninja python3 bash curl
