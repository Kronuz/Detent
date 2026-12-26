---
title: "Settings and Flags"
---

The two everyday uses of Detent are changing a number and flipping a switch.
These examples continue from the [Quick-start](/Detent/quickstart/), in the
same shell, with the authority and the agent running.

---

## Change a Numeric Setting

Every knob holds one signed 64-bit integer. Use it for limits, batch sizes,
timeouts in milliseconds, or anything else you'd otherwise hard-code:

```sh
detent set search:max_results '{"default":500}'
detent set search:timeout_ms '{"default":250}'
sleep 1
detent get search:max_results
# 500
detent get search:timeout_ms
# 250
```

<!-- e2e:begin
stdout-matches: ^500$
stdout-matches: ^250$
e2e:end -->

Each `detent set` replaces the whole definition of the key it names and leaves
every other knob alone, so it only lists the knob it changes.

In C++, read a knob with `get`, passing the value to use when the knob can't
be read; `lookup` also says why:

```cpp
std::int64_t max_results = reader.get("search:max_results", 25);

auto timeout = reader.lookup("search:timeout_ms", 250);
if (!timeout) log(detent_status_name(timeout.status));
```

---

## Toggle a Feature

A feature flag or kill switch is a knob whose values are 0 and 1. Turn a new
checkout path on:

```sh
detent set checkout:new_path '{"default":1}'
sleep 1
detent get checkout:new_path
# 1
```

<!-- e2e:begin
stdout-matches: ^1$
e2e:end -->

And off again, if anything goes wrong:

```sh
detent set checkout:new_path '{"default":0}'
sleep 1
detent get checkout:new_path
# 0
```

<!-- e2e:begin
stdout-matches: ^0$
e2e:end -->

In C++, compare the value, or read it with `get_as<bool>`, which takes only 0
and 1:

```cpp
if (reader.get_as<bool>("checkout:new_path", false)) {
    new_checkout();
} else {
    old_checkout();
}
```

:::hint[Name kill switches for what they protect]{.tip}
A common convention is `killswitch_*` for a flag that guards a risky path,
with a safe fallback of 0 at every read. When something breaks,
flipping it is one publish away, and every managed agent delivers it to the
readers on its host. The [Kill Switches](/Detent/guides/kill-switches/) guide
covers the full lifecycle.
:::

---

## Remove a Knob

A `null` value deletes the key from its namespace:

```sh
detent set search:timeout_ms null
sleep 1
detent get search:timeout_ms
# ERR missing: search:timeout_ms
```

<!-- e2e:begin
exit: 1
stderr-contains: ERR missing: search:timeout_ms
e2e:end -->

A reader returns each call's fallback for it, with the status `MISSING`, so
remove knob reads from code before removing their definitions.

---

## Fall Back for a Single Read

From the shell, `--default` supplies a value for one read when the lookup
fails, whether the knob is missing, the name is invalid or no generation exists
yet:

```sh
detent get checkout:unpublished_feature --default 0
# 0
```

<!-- e2e:begin
stdout: 0
e2e:end -->

This doesn't publish or create anything. It's the shell's form of the fallback
every library read takes; see [Errors and Failures](/Detent/reference/errors/).
Two failures bypass it, a generation that fails verification (`SOURCE_FAILURE`)
and a store the host doesn't trust (`UNTRUSTED`): the read prints the `ERR`
line and exits 1 rather than hide a damaged store. Without `--default`, a failed
read prints `ERR <status>: <name>` on stderr and exits 1.

---

## What the Shell Reader Takes

`detent get NAME` prints the knob's integer in decimal on stdout: a flag reads `1`
or `0`. Besides `--default`, a read takes:

| Flag | Meaning |
| --- | --- |
| `--hash VALUE` | The entity identifier a [rollout](/Detent/rollouts/) buckets on |
| `--switch GROUP` | The caller's [group](/Detent/group-overrides/) |
| `--managed FILE` | The managed configuration to read and, when no generation exists, to start the agent from; `--generation-dir DIR` names the store directly |
| `--system` | Read the system agent's store, and never start an agent |

When the store holds no generation yet, `detent get` starts a user agent and
waits for its first one, as the Quick-start does. The
[`detent` reference](/Detent/reference/cli/detent/) lists every flag and
environment variable.
