---
title: "Upgrading"
---

Release 1 marks nothing unstable: every surface it ships is frozen, and changes
only by the rules below. Every later release is a minor or a patch. The
repository's [upgrade and rollback contract](https://github.com/Kronuz/Detent/blob/main/docs/DEPENDENCY_UPGRADES.md#upgrade-and-rollback)
lists each frozen surface with the check that holds it.

---

## The Contract

The upgrade and rollback contract, as the project states it:

> **Order.** Upgrade runs SDK (applications), then agents, then relays, then the voters in one
> coordinated restart, then producers (whatever writes knob JSON or admin commands to the authority).
> Rollback runs in reverse. Adjacent components are at most one release apart; a skip upgrade goes
> through each release. Every release after 1 is a minor or a patch: a change that would break a frozen
> surface lands before the tag or not at all.
>
> **Two steps.** Every change to a frozen format takes two releases, and *reader* means whoever parses
> the bytes:
>
> 1. Release K reads F and F' and writes F.
> 2. Release K+1 writes F' and still reads F.

A component that reads a format upgrades before any component that writes it, so
the SDK goes first and producers last.

---

## Configuration and CLI

1. Configuration files stay strict: an unknown key is refused.
2. A release may add keys. A key added in release K+1 is optional, and its
   absence keeps K's behavior.
3. A release may add CLI flags and never removes or renames one: the previous
   release's flags are a subset of the new release's.
4. Flags, environment variables and configuration keys are frozen: release 1's
   are the baseline every later release keeps.

**Keep the previous release's configuration files before you upgrade.** A
rollback restores them with the previous binaries.

---

## Formats

| Format | Version | Compatibility |
| --- | --- | --- |
| JSON snapshots and patches | `schema_version: 1` | Frozen |
| Agent store (local generation images) | layout of release 1 | Read by the SDK, written by the agent |
| Relay mirror table | layout 1 | Refused once and rebuilt on another layout |
| Authority directory | `storage_format` 2 | Refused before the journal opens on another format |
| Distribution profile | 1 | Negotiated per request |
| Voter peer protocol | hello range of release 1 | A mixed group refuses at the hello |

The voters restart together, so the peer protocol may change between releases
only if a mixed group refuses at the hello, naming both version ranges, and
never commits divergent entries.

---

## Refusals

A rollback past the one-release window, or a change that skipped the two steps,
ends in one of these. None deletes data.

1. **Agent store.** Any other layout, older or newer, is refused once and
   refetched; no data is lost. The SDK reports `DETENT_SOURCE_FAILURE` and
   serves fallbacks until the agent republishes or the SDK rolls back.
2. **Relay mirror.** A table of another layout is refused once at startup, the
   mirror starts empty and rebuilds from upstream.
3. **Authority.** The storage stamp refuses a format the release does not read,
   before the journal opens, and changes nothing:

   ```text
   authority storage format error: <directory> is in storage format N; this build reads storage format 2; run a Detent release that reads format N (the directory is unchanged)
   ```

   Run a release that reads format N; never delete the directory.

---

## C ABI

`libdetent_reader` carries `SOVERSION 1` (`libdetent_reader.so.1`,
`@rpath/libdetent_reader.1.dylib` with compatibility version 1.0.0). The C ABI
in `detent/reader.h` (field offsets, struct sizes, status values and
`detent_version()`) is frozen for release 1, so a consumer built against one
release 1 library runs against any other. `detent::Reader` and both bindings
refuse a library whose `DETENT_ABI_VERSION` differs from their header.

Every binary prints its version: `<binary> <MAJOR.MINOR.PATCH> (<commit>)`.
