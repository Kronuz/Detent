> Status: CURRENT (2026-12-07) how `detent-authority --status` reads an authority's health, from `src/detent_authority/main.cc`, `include/detent_transport/https_client.hh` and http's client (`http_client.h`, `http_client_tls.h`).

# Authority status probe

`detent-authority --status` asks a running instance for `GET /v1/health` and prints its pid and the body. It does not start a
server and does not take the process lock.

## Target

1. The address is the authority configuration's `publisher_bind` when a configuration file is found (`--config CONFIG`, else `detent-authority.json` in the platform directory), and `127.0.0.1`
   (`detent_cli::kLoopbackHost`) otherwise. An unspecified bind address (`0.0.0.0`, `::`) probes the loopback address
   of the same family. The port is `--port`, `DETENT_AUTHORITY_PORT` or 8317.
2. With `publisher_tls` in the configuration the probe is HTTPS: it verifies the chain against the configured
   certificate authority and the name against `publisher_name` (`localhost` by default). Without it the probe is plain
   HTTP and the `Host` header is the address.

## Exchange

`detent::transport::https_health` and `detent::transport::http_health` run on http's client. Each connects
(`http::client::connect`: TCP, then for TLS a `reactor::tls::Stream` with the name bound and the handshake), and
`detail::exchange_health` writes `GET /v1/health HTTP/1.1` with `Connection: close` (`http::Request::serialize`) and
reads the reply with `http::client::exchange` into an `http::ResponseParser`, 16 KiB per read.

1. The parser's `body_bytes` and `wire_bytes` limits are `maximum_bytes` (65,536 by default); its head limits are
   http's (65,536 header bytes, 128 fields). A limit passed, or a reply cut short, throws `health response bound`.
2. A malformed reply, or bytes after it, throws `health response framing`. A status other than 200 throws
   `health endpoint failed`. A failed connect or handshake (`http::client::Error` with `trust` for a certificate or name
   that does not verify) and a failed write throw the client's own error.
3. `http::client::run` runs the probe on a private loop on the caller's thread, with one deadline on that loop for
   connect, handshake, write and read (two seconds by default); an expired deadline throws `health deadline`. A silent
   peer ends the probe at the deadline. `run` refuses a task scheduler's thread (`std::logic_error`).

`--status` prints `not reachable: <reason>` and exits 1 on any exception, and exits 0 after printing the body
otherwise. It also prints `running (pid N)` first when the pid file named for the port holds a live lock.

## Tests

`test_authority_daemon` (`tests/detent_authority/test_daemon.sh`) runs `--status` without a configuration file against a plain
daemon and checks the body. `test_authority_transport_https` covers the TLS probe's name check, body bound and
deadline, and the plain probe's deadline.
