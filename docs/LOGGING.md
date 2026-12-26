# Daemon logging

`detent-authority`, `detent-agent` and `detent-relay` use [Kronuz/logger](https://github.com/Kronuz/logger), extracted from Xapiand. Logs go to stderr with a severity marker and an ISO 8601 timestamp including milliseconds. Terminal output tints messages with the shared severity palette and gives timestamps a grey gradient; redirected output is plain by default. Tinting is the default, with no separate option. iTerm2 window customization is disabled.

```sh
# Lifecycle messages and warnings (the default).
detent-authority

# Accepted snapshots and agent publication details.
detent-authority -v
detent-agent -v

# The verbose level, the most detail the logger offers.
detent-agent -vv

# Quiet service logs, or explicit terminal color policy.
detent-authority --log-level warning --color never
detent-agent --color always
```

`--log-level` accepts `emergency`, `alert`, `critical`, `error`, `warning`, `notice`, `info`, and `debug`. The default is `info`. Each `-v` increases the selected level, capped at the library's verbose level; `--verbosity 0..2` supplies the same increment. `--color auto|always|never` controls color, and `--no-color` selects `never`. In automatic mode, `NO_COLOR` disables color. Explicit `always` overrides it. As in Xapiand, `--color truecolor`, `--color 256` and `--color 16` force a color depth; their aliases are `24bit`, `256color` and `ansi`. `on`/`off` alias `always`/`never`, and `stacked` preserves all three portable color tiers. Command-line settings override configuration.

```sh
# Preserve full RGB colors in a captured log.
detent-authority --color truecolor -v >detent.log 2>&1
```

## HTTP access logging

The authority and the relay write no HTTP access log: their deferred and owned-stream replies outlive `handle()`, so the synchronous middleware would report premature statuses. Lifecycle tinting applies to both.

Both `detent-agent.json` and `detent-authority.json` accept these fields:

```json
{"log_level":"info","verbosity":0,"color":"auto"}
```

Lifecycle messages include startup and shutdown. The managed agent logs delivery progress and failures. Host hashes, switch values, and knob values are not logged.

The daemon executables own logging initialization and shutdown. Core and HTTP libraries expose optional diagnostic callbacks without acquiring a logger dependency. The `detent` reader does not link the logger. Debug messages are compiled into Release daemon builds and filtered before formatting or evaluating arguments.

Agent background startup initializes logging after `fork()`. Background logs go to `agent.log` in the runtime directory. Foreground service managers capture stderr; use their journal or file rotation facilities. Logging drains before normal exit, including SIGTERM. Asynchronous notice, info, debug, and verbose messages are limited to 4,096 pending entries; this is an entry limit, not a byte limit. Warning and error messages bypass that limit, and critical messages use the synchronous path. A stalled sink can therefore still accumulate warnings and errors.

## Library improvements to propose upstream

1. Make iTerm2 support a build option. The logger currently fetches `cppcodec` solely for badge encoding, even when the consumer disables iTerm2 customization. An option could remove that dependency and its code for services.
2. Let `finish()` and `join()` operate without creating an unused scheduler. Both call the lazy scheduler accessor, which starts the logging thread even if every message was filtered out. A quiet service should be able to shut down without creating it.
3. Serialize sink writes across synchronous and asynchronous callers. Critical messages run inline while routine messages run on the scheduler. `StderrLogger` and `StreamLogger` call a write loop without a sink lock, so a partial write can interleave with another caller. Keep the existing EINTR and short-write handling, and handle a zero-byte write defensively.
4. Offer an explicit single-line service format with severity names and escaping for control characters. The current human format uses severity glyphs. Detent avoids logging publish contents, but paths and exception strings can still contain line breaks. A service sink should preserve one event per line.
5. Define a configuration lifecycle. Global configuration and handler registration are mutable; Detent sets them once before producers start. A freeze operation or synchronized immutable configuration would make future runtime reloads safe by construction.
6. Offer bounded delivery policies for warnings and errors as well as routine messages. The current queue limit exempts them, so repeated publisher rejections can accumulate behind a stalled sink. Let services choose bounded drop summaries or a finite blocking timeout.

These are source-review proposals. No changes were made to the upstream library repositories, and no footprint savings are claimed for them.
