---
title: "detent-authority"
---

```text
detent-authority [--config PATH] [--daemonize | --status] [--runtime-dir PATH]
                 [--port N] [--reactors N] [--max-clients N] [--max-in-flight N]
                 [--idle-timeout-ms MS] [--shutdown-timeout-ms MS] [--upstream-ca FILE] [--system]
detent-authority --status [--config PATH] [--port N]
detent-authority --version
```

The [durable authority](/Detent/guides/durable-authority/) daemon. It reads
`detent-authority.json` (one file for the process and role settings, with the
credentials in the private file it names) and listens on port `8317` unless
`--port` says otherwise (`0` binds a free port and logs it).

With no `detent-authority.json` in the configuration directories, no `--config`
and a state directory that is the caller's own, a start founds an authority of
one: it writes the configuration, credentials and certificates in the state
directory's `founded` subdirectory, prints `founded authority CLUSTER in PATH`,
and runs from them; the next start finds that file. It does not found as root,
or beside a configuration it was told to use that is absent. The
[Quick-start](/Detent/quickstart/) runs it.

---

## Options

| Option | Default | Meaning |
| --- | --- | --- |
| `--port N` | `8317` | HTTP port |
| `--reactors N` | `4` | Network reactor threads |
| `--max-clients N` | `1024` | Open connections. The daemon raises the open files limit to this plus its own descriptors (32, 4 a reactor and 4 a peer voter); an explicit value the limit cannot hold exits 78, and the default shrinks to fit with a warning, or exits 78 when not one connection fits |
| `--max-in-flight N` | `1024` | Admitted requests per reactor |
| `--idle-timeout-ms MS` | `75000` | Close an idle connection after this long (`0` = never) |
| `--shutdown-timeout-ms MS` | `35000` | Caps the 5 s grace for responses being written after SIGTERM; the drain itself is synchronous and ends when the requests do |
| `--upstream-ca FILE` | the publisher's CA | CA the `--status` probe verifies against |
| `--config PATH` | platform config dir, else the state directory's `founded` | Use this `detent-authority.json`; a path that is absent is refused, never founded |
| `--runtime-dir PATH` | platform runtime dir | Where pid and log files go |
| `--system` | | System config and runtime directories |
| `--daemonize` | | Run in the background |
| `--status` | | Query the local instance's health and PID, then exit |
| `--version` | | Print `detent-authority 1.0.0 (<commit>)`, the release and source commit, then exit |

PID and log filenames include the port, so several instances can share one
runtime directory.

---

## Environment

| Variable | Overrides |
| --- | --- |
| `DETENT_AUTHORITY_PORT` | `port` |
| `DETENT_AUTHORITY_REACTORS` | `reactors` |
| `DETENT_AUTHORITY_RUNTIME_DIR` | `runtime_dir` |

---

## Configuration

`detent-authority.json` lives in the same directories as `detent-agent.json`:

```json
{
  "secrets": "/etc/detent/authority-secrets.json",
  "port": 8317,
  "reactors": 4,
  "max_clients": 1024,
  "max_in_flight": 1024,
  "idle_timeout_ms": 75000,
  "shutdown_timeout_ms": 35000,
  "upstream_ca": "/etc/detent/ca.pem",
  "runtime_dir": "/run/detent",
  "log_level": "info",
  "verbosity": 0,
  "color": "auto"
}
```

The file also holds the authority's role settings (`cluster`, `directory`,
`voters`, the TLS and limit objects; see
[Operations: Durable Authority](/Detent/operations/authority/)). `secrets`
names the one private file ([File Permissions](/Detent/reference/configuration/#file-permissions)) that holds the producer
`credentials`; the authority refuses one that breaks its rule. Paths are relative to the
file.

---

## Status

```sh
detent-authority --status --port 8317
```

<!-- e2e:begin
stdout-matches: ^running \(pid \d+\)
stdout-matches: "mode":"durable_single_voter"
e2e:end -->

Without a configuration file, `--status` probes `127.0.0.1` over plain HTTP. With
one (`--config PATH`, `detent-authority.json` in the platform directory, or the
state directory's `founded/detent-authority.json`) it probes the publisher address in the configuration, and
checks the HTTPS endpoint with CA and name verification when the publisher uses
TLS. It reads only that file, never the secrets file or a TLS key. Either probe has a two-second deadline. A reachable instance prints its PID
and the health body and exits 0; otherwise `--status` prints `not reachable`
and exits 1.
