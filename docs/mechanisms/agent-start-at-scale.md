# Agent start at scale

`detent-agent --daemonize` returns once its managed store is ready: every followed namespace published,
or answered by the source (C4). The authority's frames export streams a session's answer in two passes
over the same frozen histories, so one answer holds a chunk of the delivery ledger, not the body
([The export](#the-export)). Before it did, the export held the whole answer in the ledger before
the first byte went out; a cold agent's first answer at 5,000,000 knobs, a full copy of every
namespace, needed more than the ledger's default 128 MiB, the export failed with `ResourcePressure`,
the authority answered 503 `distribution_unavailable`, and the agent asked again for the same answer
until its 180 s preparation bound.

At 5,000,000 knobs a cold start is ready in 12.4 s, against 1.76 s at 500,000 and 0.79 s at 100,000
([Start time](#start-time-with-the-two-pass-export)).

## The phases

The probe is `benchmarks/agent_start/run.py`: `prepare` loads user_paths' corpus (knob i is
`n<i % 100>:k<i>`, 100 namespaces) and times the start against the authority that just loaded it;
`probe` restarts the kept authority on a clone and times cold starts against it. The agent's log gives
the phases, in seconds since the spawn:

| Phase | Ends at the log line | What runs |
|---|---|---|
| open | `residency on` | configuration, store open, the monitor's first status |
| connect and export | `start phase frames` | session open; the authority encodes the whole answer, then streams it |
| receive | `start phase build` | the response received and decoded; the worker starts |
| build and verify | `builds since start: N` | one records full copy per namespace, built and hashed on the single worker |
| publish | `publication synced` | packs and selection synced (device flushes) |
| ready | `managed local store ready` | the monitor announces; `--daemonize` returns |

The authority's `/health`, polled during the start, counts each failed export in
`distribution_export_limits`, the `std::length_error` catch of its frames export
(`src/detent_authority/service_runtime.cc`). `allocators::ResourcePressure`, which a `StorageLedger`
throws at its bound, derives from `std::length_error`.

## Start time with the two-pass export

Exclusive probe jobs on the code at Detent:14675ea6 (later commits change no code), default
delivery heap (128 MiB), a cold agent against a restarted authority, BOUND 25 s. Seconds since the
spawn, median of the starts; the phases are cumulative:

| Knobs | Starts | Ready, s | Range | open | frames | build | built | published |
|---|---|---|---|---|---|---|---|---|
| 100,000 | 3 | 0.79 | 0.77 to 0.79 | 0.07 | 0.11 | 0.15 | 0.34 | 0.73 |
| 500,000 | 3 | 1.76 | 1.74 to 1.76 | 0.07 | 0.20 | 0.43 | 1.28 | 1.67 |
| 5,000,000 | 2 | 12.37 | 12.09 to 12.65 | 0.08 | 0.93 | 2.98 | 11.25 | 12.16 |

Jobs: 261226-160444-7d75c1 (100k and 500k, 6 starts, 0 over the bound), 261226-160439-70e098 (5M,
2 starts, 0 over the bound; the authority took 49.3 s to be ready before each start).

Ten times the knobs from 500k to 5M cost 7.0 times the start. The first answer arrives in 0.93 s at
5M (0.20 s at 500k); the build and verify phase, one records full copy per namespace on the single
worker, is the largest step: 8.3 s of the 12.4 (0.85 s of 1.76 at 500k), growing linearly with the
store. With the export of main (single pass) the same 5M start at the default heap fails: the
authority is ready after 164 s, the agent never is, and `--daemonize` returns at 182.1 s with its
sessions reset `unavailable` (job 261226-160505-1941bd, run at a mutant of this branch with main's `frames_export.*`).

## The cause, from the light jobs before the fix

Light jobs before the fix, one run each (the machine was shared, so publish times swing by seconds):

| Knobs | Authority | Delivery heap | Ready, s | open | frames | build | built | published |
|---|---|---|---|---|---|---|---|---|
| 100,000 | just loaded | 128 MiB | 2.27 | 0.64 | | | 1.36 | 2.11 |
| 500,000 | just loaded | 128 MiB | 3.91 | 0.11 | | | 2.95 | 3.75 |
| 5,000,000 | just loaded | 128 MiB | never: 13 exports over the bound in 180.7 s | 0.71 | | | | |
| 5,000,000 | restarted | 128 MiB | never: 13 exports over the bound | 1.91 | | | | |
| 500,000 | restarted | 8 MiB | never: requests not admitted | 0.83 | | | | |
| 500,000 | restarted | 16 MiB | never: 15 exports over the bound | 0.12 | | | | |
| 500,000 | restarted | 32 MiB | 15.21 | 0.12 | 0.42 | 1.39 | 3.47 | 15.09 |
| 500,000 | restarted | 64 MiB | 7.09 | 0.15 | 0.40 | 1.27 | 3.76 | 6.82 |
| 500,000 | restarted | 128 MiB | 21.94 | 0.32 | 0.51 | 1.09 | 2.75 | 21.74 |
| 5,000,000 | restarted | 1 GiB | 47.22 | 0.24 | 2.73 | 10.66 | 42.88 | 46.59 |

Jobs: 261226-143918-975101 (100k, 500k just loaded), 261226-144517-e4a8ab (5M just loaded),
261226-151357-1d91f0 (the 500k heap sweep), 261226-151359-469c1b (5M restarted, 128 MiB and 1 GiB).

### The phase that breaks the scaling

The export. A 500k first answer needs between 16 and 32 MiB of delivery heap, 34 to 67 bytes a knob,
so a 5M one needs 160 to 320 MiB: past the 128 MiB default at roughly 2 to 4M knobs, whatever the
authority's age. The single-pass `FramesExport` encoded the body into 64 KiB chunks it kept in the
delivery ledger, because the DTDIST01 fragments it sends carry the body's total length, known only
once the body is encoded. The memory one answer took therefore grew with the store, under a bound
that does not. The 5M capacity profile
(`tests/detent_system/presets/capacity-5000000.json`, `docs/CAPACITY_RUNTIME.md`) raises
`wire_bytes` to 512 MiB but leaves `heap_bytes` at the default, so the answer the wire bound admits
does not fit the heap that must hold it.

The agent cannot tell: 503 `distribution_unavailable` is a transient reset to it, so it retries with
backoff and the answer fails the same way each time.

With the heap lifted (1 GiB), the 5M start completes in 47 s on the shared machine; the build is its
largest phase (32 s, against 2.1 to 2.5 s at 500k), then the receive (8 s).

## The export

`FramesExport` (`src/detent_authority/frames_export.cc`) answers one session:

1. Count: a `SessionFramesEncoder` over the session's frozen histories encodes the body in bounded
   steps; the bytes are counted against the wire bound (`std::length_error` past it) and discarded.
2. Stream: a second encoder over the same frozen histories encodes the body again; each 64 KiB chunk
   goes straight to the DTDIST01 fragment encoder, whose header carries the counted length. A chunk
   that would carry the stream past the count, or an end short of it, throws `std::logic_error`
   (`distribution_frames_errors`) before the final fragment goes out.

The histories are frozen once per answer (`plan_frames`), so both passes read the same roots and
the counted length is the streamed length. The ledger holds the chunk being filled and the fragment
in flight; the body is encoded twice, so the export's CPU doubles while its memory stops growing with
the store. `tests/detent_authority/test_frames_export_buffers.cc` answers 100,000 knobs through a
1 MiB ledger and checks the streamed body against `encode_session_frames`, byte for byte.

## Other costs seen

- The authority's restart replays its journal: 45 to 73 s at 500k and 149 to 168 s at 5M on these
  stores, past `--daemonize`'s 30 s startup bound at both. The probe starts it in the foreground.
- After `ready`, the agent's next session answer is rejected once (`session response status
  rejected`) at every size; it is after readiness and does not delay it.
