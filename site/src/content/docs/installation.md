---
title: "Installation"
---

The quickest way to install Detent on macOS is Homebrew. Everywhere else, build
it from source with CMake.

---

## Homebrew

```bash
brew install Kronuz/tap/detent
```

The release pipeline checks this install by running `tests/release/services/first-run-e2e.sh` against the installed package.

That installs `detent-authority`, `detent-agent`, `detent-relay` and `detent`, plus the launchd service
templates under `$(brew --prefix)/share/detent/`. To track `main` instead of the
release, use `brew install --HEAD Kronuz/tap/detent`.

---

## RPM

Each release attaches a portable RPM per architecture (x86_64 and aarch64), built
against glibc 2.28 with OpenSSL, lz4 and zstd linked statically:

```bash
sudo dnf install ./detent-<version>-1.x86_64.rpm
```

The release pipeline checks the RPM by installing it and running `packaging/rpm/package-e2e.sh` and `tests/release/services/first-run-e2e.sh`.

It installs the four binaries under `/usr`, the systemd units for the agent,
authority and relay, and `/etc/detent` with the authority's and relay's
`.sample` files; the agent needs no file. A first install creates the `detent`
system account and starts no unit: configure first, then
`systemctl enable --now detent-agent`. See [System Services](/Detent/operations/services/).

---

## Requirements

1. **A C++20 compiler and standard library** that provide `std::jthread` and
   stop tokens. Configuration checks this before building. libc++ 20 and newer
   and recent libstdc++ provide them. The libc++ 19 that ships with the macOS
   SDK before macOS 26 hides them: configure with
   `-DCMAKE_CXX_FLAGS=-fexperimental-library`, as the Homebrew formula does.
2. **CMake 3.24** or newer.
3. **Git and network access** on the first configure: the dependencies are
   fetched with CMake `FetchContent` at the revisions in
   `cmake/dependencies.json`, except LZ4 and Zstandard, which the system
   provides when it can.
4. **OpenSSL 3.0** or newer, found on the system, for the managed agent and
   the durable authority.
5. For the integration tests only: Python 3, Bash, curl, and the `openssl`
   command-line tool on `PATH`. The running daemons don't need them.

Detent builds on **macOS**, **Linux** and **FreeBSD**; CI covers macOS and Linux.

:::hint[FreeBSD with base libc++ 19]{.caution}
libc++ 19 hides `std::jthread` behind its experimental library. Configure with
`-DCMAKE_CXX_FLAGS=-fexperimental-library`, and build every consumer of the
public C++ headers with the same flag. This opts into libc++'s experimental
API/ABI; prefer a stable libc++ 20 when it's available. Bash isn't part of the
FreeBSD base system, so install it before running the tests.
:::

---

## Building

```bash
git clone https://github.com/Kronuz/Detent.git
cd Detent
cmake -B build
cmake --build build -j
```

The docs end-to-end run (`tests/docs/run_e2e.py`) builds the checkout with `cmake` the same way before it runs the examples.

An unset build type is a Release build. That produces, under `build/src/`:

| Binary | What it is |
| --- | --- |
| `detent-authority` | The durable authority daemon |
| `detent-agent` | The host-local agent daemon |
| `detent` | The shell reader and publisher: `detent get NAME`, `detent set NAME JSON` |
| `detent-relay` | The optional relay daemon, with `-DDETENT_BUILD_RELAY=ON` |

You also get the static libraries, examples in `build/examples/`, benchmarks in
`build/benchmarks/`, and the test suite.

:::hint[Building against local library checkouts]{.tip}
To develop Detent and one of its sibling libraries together, point CMake at a
local checkout instead of the fetched copy:

```bash
cmake -B build -DFETCHCONTENT_SOURCE_DIR_REACTOR=$PWD/../reactor
```

The variable name is the dependency's `FetchContent` name in upper case, such as
`CONSENSUS`, `HTTP_LIB`, `REACTOR` or `SHA256`.
:::

### Build Options

| Option | Default | Effect |
| --- | --- | --- |
| `DETENT_BUILD_MANAGED_AGENT` | `ON` | Build managed (authority) delivery support into `detent-agent` |
| `DETENT_BUILD_RELAY` | `OFF` | Build `detent-relay`, the optional relay daemon |
| `DETENT_BUILD_AUTHORITY` | `ON` | Build `detent-authority`, the durable authority daemon, with its HTTP, reactor and consensus dependencies |
| `DETENT_BUILD_TESTS` | `ON` | Build the test suite |
| `DETENT_BUILD_EXAMPLES` | `ON` | Build `detent_demo` |
| `DETENT_BUILD_BENCHMARKS` | `ON` | Build the benchmarks |
| `DETENT_BUILD_PYTHON` | `OFF` | Build the Python binding, a C extension over `libdetent_reader` (needs Python 3 development headers) |
| `DETENT_BUILD_RUST` | `OFF` | Build the Rust binding over `libdetent_reader` (needs `cargo` and `rustc`) |
| `DETENT_INSTALL_TESTING` | `OFF` | Build the shared `libdetent_reader` and `libdetent_testing` for `cmake --install --component development` |
| `DETENT_READ_COUNTERS` | `OFF` | Count the first-read and lookup work of the reader, for diagnosis |

A reader-only build, for an application that only links `detent::reader` to
read a managed agent's generations, can skip the network stack entirely:

```bash
cmake -B build -DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_MANAGED_AGENT=OFF
```

---

## Testing

```bash
ctest --test-dir build --output-on-failure
```

The suite covers the core library (schema validation, golden hash vectors),
the reader core and the scenario table its bindings share, the agent's command
line, and the authority, delivery and local-image libraries.

---

## Installing

```bash
cmake --install build --prefix /usr/local
```

This installs `detent-authority`, `detent-agent` and `detent` (and `detent-relay` when built) into `bin/`, and the
service templates for systemd, launchd and rc.d into `share/detent/`. See
[System Services](/Detent/operations/services/) to run them under a service
manager.

---

## Using Detent from Your Own CMake Project

```cmake
include(FetchContent)
FetchContent_Declare(detent
  GIT_REPOSITORY https://github.com/Kronuz/Detent.git
  GIT_TAG        main)
FetchContent_MakeAvailable(detent)

target_link_libraries(my_app PRIVATE detent::reader)
```

`add_subdirectory()` of a local checkout works the same way. See
[Using Detent in a C++ Application](/Detent/guides/cpp-application/) for the
rest.

:::hint[Pin a revision]{.tip}
For reproducible builds, set `GIT_TAG` to a release tag such as `v1.0.0`, or to
a specific commit, rather than `main`.
:::
