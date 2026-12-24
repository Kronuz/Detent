# System services

Install the binaries in `/usr/local/bin` and run them under a dedicated, unprivileged service account. The service manager owns process startup, restarts, and logging. Daemons run in the foreground when supervised. The application-specific `--system` option selects system locations and prevents shell readers from spawning or stopping system agents. Explicit `--config PATH` and path settings override these locations.

The first run as a user, with no configuration, is the [Quick-start](../site/src/content/docs/quickstart.md); this page runs it under a service manager.

| Platform | Configuration | Agent runtime | Service state | Logs |
| --- | --- | --- | --- | --- |
| Linux | `/etc/detent` | `/run/detent` | `/var/lib/detent` | systemd journal |
| FreeBSD | `/usr/local/etc/detent` | `/var/run/detent` | `/var/db/detent` | `/var/log/detent` |
| macOS | `/Library/Application Support/Detent` | `/var/run/detent` | `/var/db/detent` | `/var/log/detent` |

Each configuration, secrets and key file, the state and the shared agent runtime take the owner and mode [file permissions](../site/src/content/docs/reference/configuration.md#file-permissions) gives them: other users can inspect the agent's status, and only the service account reads the secrets. Every published knob is visible to any local account the generation directory admits. Keep secrets out of knobs.

The templates name no configuration file. With no `detent-authority.json` in the configuration directory and an empty service state, the authority founds an authority of one in `founded/` under its service state, and the agent, with no managed file named, reads that founded `managed.json`. To run an operator's configuration instead, create `detent-agent.json` and `detent-authority.json` in the configuration directory before the first start: a present file decides, and founding never writes the configuration directory. `detent-authority.json` holds the authority's process and role settings in one file and names, with `secrets`, the private file that holds its credentials:

```json
{"secrets": "/etc/detent/authority-secrets.json", "...": "the role settings"}
```

The agent configuration names the private managed configuration; with neither it nor a founded `managed.json`, the agent exits with `no source configured`:

```json
{"managed_path": "/etc/detent/managed.json"}
```

Before the agent has published a generation, `detent get --default VALUE` prints its fallback, and an application's `Reader` returns each call's fallback with `DETENT_UNAVAILABLE`.

## Linux: systemd

Create the `detent` system user and group without a login shell. Install the units from `packaging/systemd/` in `/etc/systemd/system/`. systemd creates and owns the runtime and state directories using `RuntimeDirectory=` and `StateDirectory=`. stdout and stderr go to the journal; avoid a second, application-managed log file and rotation policy.

```sh
sudo systemctl daemon-reload
sudo systemctl enable --now detent-authority detent-agent
journalctl -u detent-authority -u detent-agent
/usr/local/bin/detent get search:max_results --system
```

The units run as `detent`, restrict filesystem writes, and grant no extra capabilities. An agent can run on a host without a local `detent-authority`; point its config at the remote source. Config changes require a restart.

## macOS: launchd

Create a service account and group named `_detent`, without an interactive login. Create `/var/run/detent`, `/var/db/detent` and `/var/log/detent` with the owner and modes [file permissions](../site/src/content/docs/reference/configuration.md#file-permissions) gives them. The root-owned `org.detent.prepare-runtime` launch job recreates only the runtime directory after reboot. launchd has no ordering guarantee between these jobs; the agent retries through `KeepAlive` if it starts before directory preparation completes. Persistent state and log directories are provisioned at installation. The agent itself does not escalate privileges.

Install `packaging/launchd/org.detent.*.plist` in `/Library/LaunchDaemons/` with the owner and mode [file permissions](../site/src/content/docs/reference/configuration.md#file-permissions) gives a plist. Adjust `/usr/local/bin` if installation uses a different prefix. Use `launchctl bootstrap system PLIST` and `launchctl bootout system PLIST` to load and unload. launchd owns restarts and captures stdout/stderr in `/var/log/detent`. Configure log rotation using the host's logging policy. Do not use the agent's `--daemonize` option.

## FreeBSD: rc.d

Create the `detent` service user and group. Install `packaging/rc.d/detent_authority` and `packaging/rc.d/detent_agent` in `/usr/local/etc/rc.d/` with the mode [file permissions](../site/src/content/docs/reference/configuration.md#file-permissions) gives an rc.d script. The scripts use `daemon(8)` as supervisor with separate supervisor pidfiles, run the programs as `detent`, and write output to `/var/log/detent`. The start hook recreates service-owned directories after reboot. Enable `detent_authority_enable="YES"` and `detent_agent_enable="YES"` in `/etc/rc.conf`. Manage them with `service detent_authority start` and `service detent_agent start`. Add `/var/log/detent/*.log` to the host's `newsyslog` policy; send HUP to the daemon supervisor to reopen output after rotation.

## Operations and deployment limits

`detent get NAME --system` and `detent-agent --status --system` attach to the managed agent. If it is absent, `get` reports that the service must be started through its manager. It never starts a private replacement in a user's home. `--default VALUE` still provides a per-call fallback. Stop and restart through the service manager, not `service-manager stop`.

The durable authority has bearer-authenticated publisher requests, verified publisher TLS and mutually authenticated fixed-voter transport; configure it using the [authority transport guide](AUTHORITY_TRANSPORT.md). Read the audit report for remaining deployment limits.

These templates are deployment artifacts, not an installer that modifies the host. Native service-manager integration must be verified on each platform. macOS functional tests do not validate systemd or FreeBSD rc.d at runtime.

References: [systemd directory management](https://github.com/systemd/systemd/blob/main/man/systemd.exec.xml), [launchd process supervision](https://developer.apple.com/library/archive/documentation/MacOSX/Conceptual/BPSystemStartup/Chapters/CreatingLaunchdJobs.html), [FreeBSD rc.d](https://docs.freebsd.org/en/articles/rc-scripting/), [FreeBSD daemon](https://man.freebsd.org/cgi/man.cgi?apropos=0&manpath=FreeBSD+14.2-RELEASE&query=daemon&sektion=8).

## Log controls

Both daemons emit timestamped, severity-marked logs to stderr. The default level is `info`; use `log_level`, numeric `verbosity`, and `color` in the service's JSON configuration, or `--log-level`, `-v`, and `--color` on the command line. Automatic color produces plain output when redirected. Use `color: "never"` when the service manager allocates a terminal. See [Daemon logging](LOGGING.md) for examples, lifecycle behavior, and measured footprint.

## Foreground, background, and status

Both `detent-agent` and `detent-authority` run directly in the foreground. They accept `--daemonize` for unmanaged user operation, `--runtime-dir PATH`, and read-only `--status`. Lifecycle subcommands are removed. Detached startup reports readiness or an error to the caller; logs remain in the selected runtime directory.

`detent-agent --status` reports the locked PID and, with a generation directory, the durable revision and knob count. `detent-authority --status` queries the configured local port's health endpoint and reports the PID when a local lock is available. Neither status operation starts a daemon. Send SIGTERM to stop an unmanaged process; service managers own supervised stop/restart. `--system --daemonize` and `--status --daemonize` fail for both binaries.

## Durable authority

`detent-authority --config CONFIG` runs the authority in the foreground under the same service-manager conventions. Keep `detent-authority.json` and its secrets file, which holds the credentials, at the owner and mode [file permissions](../site/src/content/docs/reference/configuration.md#file-permissions) gives them; the authority refuses either otherwise. Provision a private state-directory parent owned by the service account and use a separate authority directory. Loopback single-voter and authenticated fixed-voter configurations are supported. [The authority guide](AUTHORITY_ARCHITECTURE.md) describes durability and retry boundaries; [authority transport](AUTHORITY_TRANSPORT.md) specifies TLS, peer identities and replicated configuration. The opt-in managed agent consumes this authenticated endpoint; see [managed delivery configuration](USAGE.md#managed-authority-delivery). The assembled managed-agent/SDK component has Architect acceptance; sustained fleet qualification remains separate.

### Managed agent state

Managed agent generations are persistent state, separate from authority data and runtime PID files. System defaults are `/var/lib/detent-agent` on Linux and `/var/db/detent-agent` on macOS and FreeBSD. The systemd template provisions `StateDirectory=detent-agent`; the FreeBSD template provisions the matching directory. Provision the macOS directory with the same service-account owner and permissions before loading its job.

Keep the managed credential file `managed.json` private and distribute public `detent-agent.json` configuration separately, each with the owner and mode [file permissions](../site/src/content/docs/reference/configuration.md#file-permissions) gives it.

System artifacts default to the mode [file permissions](../site/src/content/docs/reference/configuration.md#file-permissions) gives them, so application accounts can read and lease generations; a private deployment can select the group mode and a shared group. Directory traversal permission must match the intended readers. Authority storage remains private. Journald, launchd, or the configured rc logging owns supervised logs; runtime PID paths remain temporary.

## Durable relay service

Build `detent-relay` with `DETENT_BUILD_RELAY=ON` and install the matching systemd, launchd or rc.d template. It follows foreground supervision, `--system`, `--config`, `--status`, logging and unmanaged `--daemonize` conventions. The default private configuration is `detent-relay.json`; TLS listens on loopback port `8318` unless configured otherwise. Configure the mirror's upstream credential and the downstream namespace grants before startup; see [the relay guide](RELAY.md).

The relay's mirror directory takes the owner and mode [file permissions](../site/src/content/docs/reference/configuration.md#file-permissions) gives it. Readers consume the relay through authenticated TLS; application readers access their own agent generations. The relay is ready after the mirror's first sync, and it drains requests in flight before stopping the mirror thread.

### Reader capacity and service credentials

Set public `publisher_user` to the numeric UID of the configured agent service account (`id -u detent`, or `id -u _detent` on macOS) when provisioning `detent-agent.json`. Keep it synchronized with service-manager user overrides. Without this setting, system readers resolve the platform's default service account; they never infer trust from a generation directory's owner. Public reader configuration contains no delivery credentials. Managed startup and automatic reads allow up to 180 seconds for preparation, covering the measured approximately 60-second 5M full recovery with additional publication and drainage headroom; this allowance is not a certified recovery-time bound.

Applications and service status checks use the public `detent-agent.json` reader settings described in [usage](USAGE.md#managed-reader-capacity). Configure `reader_records`, image bounds and reader heap/mapping budgets for the admitted deployment size; the private daemon capacity does not automatically authorize a reader increase. The agent checks every field of that file alike, against its row in [file permissions](../site/src/content/docs/reference/configuration.md#file-permissions). Keep TLS material and tokens in the existing private managed configuration.
