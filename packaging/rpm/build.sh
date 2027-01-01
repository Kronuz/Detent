#!/usr/bin/env bash
# Builds the detent RPM inside a rockylinux:8 container (docs/design/release-candidate.md D11),
# as EternalTerminal's .github/ci/rpm/build.sh does.
#
# EL8's glibc 2.28 is the floor every newer distribution meets. gcc-toolset-14 links the libstdc++
# symbols newer than EL8's into the binaries. EL8 ships OpenSSL 1.1 and Detent needs 3, so OpenSSL,
# lz4 and zstd build here statically from the sources pins.json names, each tarball checked against
# its SHA-256: the package needs only glibc, libstdc++ and libz at runtime. EL8's kernel headers
# (4.18) lack io_uring operations the completion library names, so the build compiles against a
# pinned LTS kernel's UAPI headers; the running kernel is probed at runtime. CPack's settings are
# cpack.cmake's, passed as CMAKE_PROJECT_INCLUDE.
#
# Usage: build.sh SOURCE_DIR OUTPUT_DIR
set -euo pipefail

src=$(cd "$1" && pwd)
out=$2
mkdir -p "$out"
here=$src/packaging/rpm

dnf install -y dnf-plugins-core epel-release
dnf config-manager --set-enabled powertools
dnf install -y \
	cmake \
	cpio \
	curl \
	file \
	gcc-toolset-14 \
	gcc-toolset-14-libatomic-devel \
	git \
	kernel-headers \
	make \
	ninja-build \
	perl \
	perl-IPC-Cmd \
	perl-Time-Piece \
	python3.11 \
	rpm-build \
	rsync \
	tar \
	xz \
	zlib-devel

# shellcheck disable=SC1091
source /opt/rh/gcc-toolset-14/enable
# The checkout belongs to the runner's user, not the container's root.
git config --global --add safe.directory '*'

deps=/opt/detent-deps
work=$(mktemp -d)
jobs=$(nproc)

pin() { # NAME FIELD: a field of pins.json's entry NAME
	python3.11 -c 'import json, sys; print(next(p for p in json.load(open(sys.argv[1])) if p["name"] == sys.argv[2])[sys.argv[3]])' \
		"$here/pins.json" "$1" "$2"
}

fetch() { # NAME: downloads and unpacks NAME's pinned tarball into $work/NAME, checking its SHA-256
	local name=$1 tarball=$work/$1.tarball
	curl -fsSL --retry 3 -o "$tarball" "$(pin "$name" url)"
	echo "$(pin "$name" sha256)  $tarball" | sha256sum -c - || { echo "FAIL pins: $name tarball SHA-256" >&2; exit 1; }
	mkdir "$work/$name"
	tar -C "$work/$name" --strip-components=1 -xf "$tarball"
}

fetch linux-headers
make -C "$work/linux-headers" headers_install INSTALL_HDR_PATH="$deps"
rm -rf "$work/linux-headers"

fetch openssl
# OPENSSLDIR is EL's: a host's configuration and CA bundle, when one names them, are found there.
(cd "$work/openssl" &&
	./Configure "linux-$(uname -m)" no-shared no-tests no-docs no-apps -fPIC --prefix="$deps" --libdir=lib \
		--openssldir=/etc/pki/tls &&
	make -j"$jobs" build_libs && make install_dev)

fetch lz4
make -C "$work/lz4/lib" -j"$jobs" install BUILD_SHARED=no CFLAGS="-O2 -fPIC" PREFIX="$deps" LIBDIR="$deps/lib"

fetch zstd
cmake -S "$work/zstd/build/cmake" -B "$work/zstd-build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX="$deps" -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
	-DZSTD_BUILD_SHARED=OFF -DZSTD_BUILD_STATIC=ON -DZSTD_BUILD_PROGRAMS=OFF -DZSTD_BUILD_TESTS=OFF
cmake --build "$work/zstd-build" && cmake --install "$work/zstd-build"

build=$work/detent
cmake -S "$src" -B "$build" -G Ninja \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX=/usr \
	-DCMAKE_PREFIX_PATH="$deps" \
	"-DCMAKE_C_FLAGS=-isystem $deps/include" \
	"-DCMAKE_CXX_FLAGS=-isystem $deps/include" \
	-DOPENSSL_ROOT_DIR="$deps" \
	-DOPENSSL_USE_STATIC_LIBS=TRUE \
	-DCMAKE_PROJECT_INCLUDE="$here/cpack.cmake" \
	-DDETENT_BUILD_AUTHORITY=ON \
	-DDETENT_BUILD_RELAY=ON \
	-DDETENT_BUILD_MANAGED_AGENT=ON \
	-DDETENT_BUILD_TESTS=OFF \
	-DDETENT_BUILD_EXAMPLES=OFF \
	-DDETENT_BUILD_BENCHMARKS=OFF
cmake --build "$build"
(cd "$build" && cpack -G RPM)

# The census each packaged binary carries (src/detent_cli/census.hh), read from the package's own
# files: every input of the table it starts has a row or an exclusion in release 1's table.
payload=$work/payload
mkdir "$payload"
for rpm in "$build"/*.rpm; do (cd "$payload" && rpm2cpio "$rpm" | cpio -idm --quiet); done
python3.11 -I "$src/tests/release/compat/config_dump.py" census \
	--image authority="$payload/usr/bin/detent-authority" --image relay="$payload/usr/bin/detent-relay" \
	--image agent="$payload/usr/bin/detent-agent" --image get="$payload/usr/bin/detent" \
	"$src/tests/release/fixtures/config/inputs.txt"

for rpm in "$build"/*.rpm; do
	rpm -qip "$rpm"
	rpm -qpR "$rpm"
	rpm -qplv "$rpm"
	# Nothing but glibc, libstdc++, libgcc and libz is linked dynamically.
	if rpm -qpR "$rpm" | grep -E '^lib' | grep -Ev '^(libc|libm|libdl|libpthread|librt|libstdc\+\+|libgcc_s|libz|ld-linux)[.-]'; then
		echo "FAIL rpm: $(basename "$rpm") requires a library beyond glibc, libstdc++ and libz" >&2
		exit 1
	fi
	cp "$rpm" "$out/"
done
