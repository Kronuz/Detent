---
title: "Quick-start"
---

This guide installs Detent, starts an authority on your own machine, publishes a
knob and reads it from the shell, in three commands. There are no certificates
to make, no tokens to copy and no configuration file to write: the first start
founds everything. The authority listens only on 127.0.0.1. **DON'T PANIC**, it
takes a few minutes.

Run the commands in order, in one terminal, as your own user. The next pages
continue in the same shell.

---

## Installing and Running

### Using Homebrew under macOS

```bash
brew install Kronuz/tap/detent
```

The release pipeline checks this install by running `tests/release/services/first-run-e2e.sh` against the installed package.

### Using the RPM under Linux

Each release attaches a portable RPM per architecture:

```bash
sudo dnf install ./detent-<version>-1.x86_64.rpm
```

The release pipeline checks the RPM by installing it and running `packaging/rpm/package-e2e.sh` and `tests/release/services/first-run-e2e.sh`.

### Building from Source

Without a package, build the programs from a clone and put them on your `PATH`:

```bash
git clone https://github.com/Kronuz/Detent.git
cd Detent
cmake -B build -DDETENT_BUILD_TESTS=OFF -DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_BENCHMARKS=OFF
cmake --build build -j 4
export PATH="$PWD/build/src:$PATH"
```

The docs end-to-end run (`tests/docs/run_e2e.py`) builds the checkout with `cmake` the same way before it runs the examples.

The [Installation](/Detent/installation/) section covers compiler requirements,
build options and platform notes.

### The programs

Every route installs the three programs the guide runs: `detent-authority`, the
authority; `detent-agent`, the managed agent; and `detent`, the shell reader.
Ask each for its version:

```sh
detent-authority --version
detent-agent --version
detent --version
# detent-authority 1.0.0 (3f9a1c2)
# detent-agent 1.0.0 (3f9a1c2)
# detent 1.0.0 (3f9a1c2)
```

<!-- e2e:begin
stdout-matches: ^detent-authority \d+\.\d+\.\d+ \(
stdout-matches: ^detent-agent \d+\.\d+\.\d+ \(
stdout-matches: ^detent \d+\.\d+\.\d+ \(
e2e:end -->

The packages also install service units for systemd and launchd; the guide
starts nothing through them. [Running It for Real](#running-it-for-real) covers
the services.

---

## The First Run

Each command is followed by what it prints. Founding does not run as root: run these commands as your own user, or start the system service, which founds as its own account.

### 1. Start the authority

```sh
detent-authority --daemonize
# detent-authority: founded authority 3f9a1c2e5b7d4e8f9a0b1c2d3e4f5a6b in /home/you/.local/state/detent/founded
```

<!-- e2e:begin
stderr-contains: detent-authority: founded authority
run: test -s "$DETENT_E2E_STATE/founded/detent-authority.json" && test -s "$DETENT_E2E_STATE/founded/managed.json" && test -s "$DETENT_E2E_STATE/founded/producer.json" && test -s "$DETENT_E2E_STATE/founded/tls/ca.pem"
run: for f in managed producer; do sed -i.bak 's/"ca": "tls\/ca.pem"/"ca": "tls\/ca.pem", "port": 8317/' "$DETENT_E2E_STATE/founded/$f.json" && rm "$DETENT_E2E_STATE/founded/$f.json.bak"; done
run: detent-authority --status | grep -q '^running'
e2e:end -->

It found no configuration, so it founded an authority of one: a random identity,
a certificate authority, a certificate for `localhost`, and two credentials, one
that publishes and one that only reads. It wrote them as the files an operator
writes, and started serving HTTPS on 127.0.0.1 port 8317. The line it printed
names the directory that holds them. That directory holds secrets (the keys and
both tokens), at the modes [File Permissions](/Detent/reference/configuration/#file-permissions)
gives them: keep it out of a dotfile repository. The founded `managed.json` and
`producer.json` name no port, so they reach the default, 8317: `--port` moves the
authority and not them, so add a `"port"` to both when you change it.

The next start finds those files and runs from them. A configuration file you
write in the [configuration directory](/Detent/reference/configuration/) takes
over from the founded one.

### 2. Publish a knob

```sh
detent set search:max_results '{"default":25}'
# applied revision=1
```

<!-- e2e:begin
stdout: applied revision=1
e2e:end -->

`detent set` publishes one knob definition through the authority, with the
credential founding wrote. A knob is named `namespace:key`; the definition is
JSON, and `null` deletes the knob. It exits 0 when the authority applied the
definition or it was already in force, and 1 when the authority refused it.

### 3. Read it

```sh
detent get search:max_results
# 25
```

<!-- e2e:begin
stdout: 25
e2e:end -->

No generation was on disk yet, so `detent get` started the agent: it connected
to the authority with the other credential, verified its certificate, and
published the first generation on disk. The read maps that generation and never touches
the network. Every later read, from the shell or from your application, costs
one lookup.

---

## Change a Value

Publish a new definition. Nothing restarts:

```sh
detent set search:max_results '{"default":100}'
# applied revision=2
sleep 1
detent get search:max_results
# 100
```

<!-- e2e:begin
stdout-matches: ^applied revision=2$
stdout-matches: ^100$
e2e:end -->

`sleep 1` gives the agent time to deliver the update. Your applications see it
the same way: the next read after the update lands returns the new value, with
no restart and no redeploy.

---

## Where Everything Is

The authority founded its files in the state directory's `founded` subdirectory,
and the commands above keep their state beside it:

| Path in the state directory | Holds |
| --- | --- |
| `founded/detent-authority.json` | The authority's configuration, read when no configuration file is in the configuration directory |
| `founded/authority-secrets.json` | Both credentials |
| `founded/managed.json` | The agent's credential and the authority's identity |
| `founded/producer.json` | `detent set`'s credential |
| `founded/tls/` | The certificate authority and the authority's certificate and keys |
| `authority/`, `authority.history/` | The authority's durable store |
| `agent/` | The agent's generations, which `detent get` reads |
| `producer/` | `detent set`'s session and sequence, so a command that lost its answer is retried exactly once |

The state directory is `$XDG_STATE_HOME/detent`, else `~/.local/state/detent`
on Linux and `~/Library/Application Support/Detent/state` on macOS. Setting
`XDG_STATE_HOME` for one shell and not another puts them in two places, so set it
everywhere or nowhere. On macOS, `brew services` runs the agent with no
`XDG_STATE_HOME`, whatever your shell sets.

:::hint[A state directory that is not yours is refused]{.caution}
Founding writes only in a state directory that is the caller's own. One that is
a symbolic link, another user's, or writable by others is refused by name, and
nothing is created in it. For a link, point `XDG_STATE_HOME` at the target: set
it to the directory that holds the link's target (for `~/.local/state/detent`
linking to `/data/state/detent`, `export XDG_STATE_HOME=/data/state`) in every
shell and service that runs Detent. For the other two, fix the directory's owner
or mode.
:::

---

## Running It for Real

The same files serve one host in production under a service manager, as the
service account: on Linux, `sudo systemctl enable --now detent-authority
detent-agent` founds into `/var/lib/detent/founded`, after which any local user
reads with `detent get search:max_results --system`. On macOS, `brew services
start detent` runs the agent for your user and `detent-authority --daemonize`
runs the authority, which a reboot stops. [System Services](/Detent/operations/services/)
has each platform's steps, and [Security](/Detent/operations/security/) lists
what a second host needs.

---

The next pages walk through each idea in turn, in the same shell:

1. [Basic Concepts](/Detent/basics/): knobs, snapshots, versions and fallbacks.
2. [Settings and Flags](/Detent/settings-and-flags/): numeric settings and on/off switches.
3. [Gradual Rollouts](/Detent/rollouts/): percentage ramps with stable buckets.
4. [Group Overrides](/Detent/group-overrides/): forcing or ramping specific groups.
5. [Next Steps](/Detent/next/): stopping the daemons, and where to go from here.
