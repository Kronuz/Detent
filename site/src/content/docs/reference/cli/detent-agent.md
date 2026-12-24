---
title: "detent-agent"
---

```text
detent-agent --managed PRIVATE_CONFIG [--daemonize] [--generation-dir PATH]
             [--initialize-managed] [--shutdown-timeout-ms MS]
detent-agent --status
detent-agent --help | -h
detent-agent --version
```

The host-local agent. It receives authenticated deliveries from the durable
authority (or a relay) and publishes immutable generations on disk. Its source
is `--managed` (or `managed_path` in `detent-agent.json`) when one is named, else
the `founded/managed.json` that a founded authority wrote in the state directory;
with neither it exits with status 1 and `no source configured`. It creates an
absent or empty store directory when it starts, never as root.

`--version` prints one line, the binary, its release and the source commit it was
built from (`detent-agent 1.0.0 (<commit>)`), and exits 0.

---

## Managed Options

| Option | Meaning |
| --- | --- |
| `--managed PRIVATE_CONFIG` | The private credential file, `managed.json` |
| `--generation-dir PATH` | Durable generation directory |
| `--initialize-managed` | Provision an empty generation directory (first start only) |
| `--shutdown-timeout-ms MS` | Bound on draining after SIGINT or SIGTERM (default `35000`; `shutdown_timeout_ms` in `detent-agent.json`) |

See [Managed Delivery](/Detent/guides/managed-delivery/) for `managed.json`.

## Common Options

| Option | Meaning |
| --- | --- |
| `--config PATH` | Use this `detent-agent.json` |
| `--runtime-dir PATH` | Directory for `agent.pid` and `agent.log` |
| `--system` | Use system configuration and runtime locations |
| `--daemonize` | Run in the background (user operation only) |
| `--status` | Report the running agent and its durable generation, then exit |

`--system --daemonize` and `--status --daemonize` are rejected.

SIGINT or SIGTERM closes delivery and drains within `--shutdown-timeout-ms`, then
exits 0 (`75` when work was left). A second signal hurries the stop: a drain not
finished is abandoned one grace (5 s) later, not at the bound. A third flushes and dies.

---

## Status

```sh
detent-agent --status
# running (pid 65214)
# durable revision=3 knob_count=2 namespace=search
```

<!-- e2e:begin
stdout-matches: ^running \(pid \d+\)$
stdout-matches: ^durable revision=\d+ knob_count=\d+ namespace=search$
e2e:end -->

With a generation directory (`--generation-dir PATH`, or implied by the managed
source), `--status` also reports the durable revision and count of each
namespace independently of whether the process is running. The exit status is 0 when the
agent is running and 1 otherwise.

---

## Environment

| Variable | Meaning |
| --- | --- |
| `DETENT_MANAGED_CONFIG` | Private managed configuration |
| `DETENT_GENERATION_DIR` | Durable generation directory |
| `DETENT_RUNTIME_DIR` | Runtime directory |

---

## Files

| File | Location | Purpose |
| --- | --- | --- |
| `detent-agent.json` | Config directory | Optional configuration |
| `agent.pid` | Runtime directory | Lock and PID |
| `agent.log` | Runtime directory | Background (`--daemonize`) logs |

The runtime directory defaults to `$XDG_RUNTIME_DIR/detent`, else a private
`detent-<uid>` directory under `$TMPDIR`; system agents use
`/run/detent` on Linux and `/var/run/detent` on BSD and macOS.
