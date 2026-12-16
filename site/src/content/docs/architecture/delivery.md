---
title: "Delivery and Local Images"
---

Managed delivery moves committed authority state to hosts and makes it
readable without any per-read I/O.

---

## End to End

```d2 alt="The authority answers a session's next from each namespace's retained history with a full copy, blocks or entries framed in MessagePack; the managed agent validates the frames against the store it holds, builds a new immutable image, publishes it with a descriptor swap, and readers lease and map the selected generation"
direction: down
authority: "Authority\n(read lease, per-namespace history)"
encode: "Frames\n(full copy | blocks | entries)"
frames: "Bounded fragments\n(raw or zstd)"
agent: "Managed agent\n(validate against its store)"
build: "Builder\n(new immutable image)"
select: "Atomic descriptor swap\n(DTSELECT)"
readers: "Readers\n(lease + mmap)"
authority -> encode -> frames -> agent -> build -> select -> readers
```

---

## Sessions and Cursors

A **session** is opened by a credential and binds its principal and policy
epoch. It holds no position, and an id grants no access by itself: every name
a request follows must match one of the credential's namespace patterns.

A **cursor** names exactly where a host is for one namespace: the incarnation
of the namespace's store and a position in its history, under the authority's
cluster. Every `next` carries the cursor of each followed namespace it holds a
store of, and the authority answers each namespace from its own retained
history. Entries past the cursor answer a cursor the ring covers; compacted
blocks answer one further back; a full copy answers a cursor of another
incarnation or cluster, or none. A namespace already current is not answered,
and a `next` with nothing to say returns `204` when its wait ends. A store at
another incarnation is never patched.

---

## The Codec

Delivery uses a narrow, typed MessagePack schema with its own bounded parser
rather than a general MessagePack library. In the 500,000-knob comparison it
measured 123–130 ms to encode and 621–627 ms to decode. JSON with zstd produced
about half the compressed bytes for more CPU; Protobuf Lite used more CPU in
the same corpus. Every structural, semantic and decompression limit is
checked before allocation.

---

## Immutable Generations

Each generation is a single image file:

1. A 192-byte header binding the complete cursor and semantic profile.
2. 24-byte namespace rows with revision watermarks.
3. 48-byte record rows with namespace index, key revision and definition.
4. 24-byte override rows.
5. One dense string region.

All integers are big-endian; every region, ordering and string is validated
before a reader is exposed to it. A separate 176-byte `DTSELECT` descriptor,
named `selected`, records the active generation's identity, length, SHA-256
checksum, cursor and profile. Files are named only from the generation's hex
identity, so knob names never become paths.

Publication writes and syncs a complete new image, then atomically replaces the
descriptor. Readers:

1. Open the directory and descriptor without following symlinks, and check
   ownership, link counts and permissions.
2. Take a shared, non-blocking lock on the generation's lease file.
3. Verify length and checksum, validate every row, and map the image.

Cleanup must take an exclusive lock on the same lease before deleting a retired
image, so a pinned generation is never removed under a reader. Nobody ever
modifies a sealed image, so a reader never races a writer.

---

## Resource Accounting

The managed agent charges every byte it holds against explicit ledgers: heap,
mapped address space, named disk bytes, disk entries and generations. Disk
lifecycle is tracked with durable ownership records, a streaming census at
startup, and batched, lease-protected garbage collection. Failure to publish
keeps the previous selection, and recovery after a crash re-derives the exact
state from disk instead of guessing.

---

## Status

Managed delivery, sessions, the [relay](/Detent/architecture/relay/)
and incremental paged publication are
implemented with component acceptance. Sustained fleet qualification remains
open; see the [Roadmap](/Detent/roadmap/).
