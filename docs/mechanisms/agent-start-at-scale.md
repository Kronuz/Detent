# Agent start at scale

`detent-agent --daemonize` returns once its managed store is ready: every followed namespace published,
or answered by the source (C4). Against an authority holding 5,000,000 knobs at the defaults, it never
gets there. The authority holds a session's whole answer in its delivery ledger before it sends the
first byte, and a cold agent's first answer, a full copy of every namespace, needs more than the
ledger's default 128 MiB. The export fails with `ResourcePressure`, the authority answers 503
`distribution_unavailable`, and the agent asks again for the same answer until its 180 s preparation
bound.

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

Light jobs, one run each (the machine was shared, so publish times swing by seconds):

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

## The phase that breaks the scaling

The export. A 500k first answer needs between 16 and 32 MiB of delivery heap, 34 to 67 bytes a knob,
so a 5M one needs 160 to 320 MiB: past the 128 MiB default at roughly 2 to 4M knobs, whatever the
authority's age. `FramesExport` (`src/detent_authority/frames_export.cc`) encodes the body into
64 KiB chunks it keeps in the delivery ledger, because the DTDIST01 fragments it sends carry the
body's total length, known only once the body is encoded. The memory one answer takes therefore grows
with the store, under a bound that does not. The 5M capacity profile
(`tests/detent_system/presets/capacity-5000000.json`, `docs/CAPACITY_RUNTIME.md`) raises
`wire_bytes` to 512 MiB but leaves `heap_bytes` at the default, so the answer the wire bound admits
does not fit the heap that must hold it.

The agent cannot tell: 503 `distribution_unavailable` is a transient reset to it, so it retries with
backoff and the answer fails the same way each time.

With the heap lifted (1 GiB), the 5M start completes in 47 s on the shared machine; the build is its
largest phase (32 s, against 2.1 to 2.5 s at 500k), then the receive (8 s).

## Other costs seen

- The authority's restart replays its journal: 45 to 73 s at 500k and 149 to 168 s at 5M on these
  stores, past `--daemonize`'s 30 s startup bound at both. The probe starts it in the foreground.
- After `ready`, the agent's next session answer is rejected once (`session response status
  rejected`) at every size; it is after readiness and does not delay it.
