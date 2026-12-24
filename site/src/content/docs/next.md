---
title: "Next Steps"
---

You've run an authority and a managed agent, published knobs, read them from
the shell, ramped a rollout and overridden groups. Here's where to go next,
depending on what you're building.

---

## Stop the Quick-start Daemons

The authority and the agent keep running in the background. Check the agent,
stop both, and remove the state directory:

```sh
detent-agent --status
# running (pid 98461)
# durable revision=13 knob_count=3 namespace=payments
kill "$(detent-agent --status | sed -n 's/^running (pid \([0-9]*\)).*/\1/p')" \
     "$(detent-authority --status | sed -n 's/^running (pid \([0-9]*\)).*/\1/p')"
rm -rf "${XDG_STATE_HOME:-$HOME/.local/state}/detent" "$HOME/Library/Application Support/Detent/state"
```

The authority's store, its founded files and credentials, the agent's
generations and `detent set`'s sessions live in the state directory (see
[Where Everything Is](/Detent/quickstart/#where-everything-is)), so removing it
resets the tutorial: the next `detent-authority --daemonize` founds a new
authority. The last line removes the Linux location, or `XDG_STATE_HOME`'s, and
the macOS one; the one that does not exist is skipped.

---

## Read Knobs from Your Application

1. [Using Detent in a C++ Application](/Detent/guides/cpp-application/): link
   the library, open one reader, and read knobs.
2. [Python and Rust](/Detent/guides/python-and-rust/): the language bindings.
3. [Shell Scripts and the Agent](/Detent/guides/shell-and-agent/): read knobs
   from any process on the host.

## Run It for Real

1. [System Services](/Detent/operations/services/): systemd, launchd and rc.d.
2. [Security](/Detent/operations/security/): what Detent does and doesn't
   protect.
3. [Durable Authority](/Detent/guides/durable-authority/): authenticated,
   transactional publishing with durable consensus.
4. [Managed Delivery](/Detent/guides/managed-delivery/): the agent's
   credential, configuration, startup and resource bounds.

## Understand It

1. [Evaluation Semantics](/Detent/reference/evaluation/): the precise rules.
2. [Architecture](/Detent/architecture/): how reads stay allocation-free and
   updates stay atomic.
3. [Roadmap](/Detent/roadmap/): what's done, what's in progress, and what's
   still missing.
