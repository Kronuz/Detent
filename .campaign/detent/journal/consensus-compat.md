# consensus-compat: journal

State: blocked on lead: msg-1340, file set for R2 item 5's knob (core.h) and fuzz/hello_fuzz.cc
Quest: .campaign/detent/quests/consensus-compat.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-16 round 1 started at consensus:fbb69f5. Read R2 (Xapiand:c0ffd7d3e compatibility.md
  "Requests to Detent's lead"), node_hello.h, hello.h (Peers), links.h, storage.h, membership.h,
  journal fa01cde's Format/Unsupported/judge (journal-compat landed it; one shape: reuse it).
- Building the in-file-set parts: hello items 1-3 (judge DTHL family/version apart via
  journal::Format, `HelloRefused` for a longer hello and reserved flags, `negotiate_wire` and
  `Link::wire`), the floor pinned (`wire_floor`/`rpc_floor` = 1), storage item 6 (RFTINIT/RFTJOIN/
  RFTBTCH/RFTHARD judged, unknown version -> journal::Unsupported before any change),
  `encode_membership(m, version)` in membership.h, docs hello.md/admission.md.
- consensus:2d12b22 code (hello/storage/knob encoder/tests), consensus:<docs> hello.md,
  admission.md (N1, N4), six mutants in test/transport/mutant_commit.py. Lead asked by msg-1340
  (file set, item 5's carrier). Probe job 261216-140419-7da711 builds the targeted tests.

## Next

1. Read probe 261216-142217-c077d2 (build + node_hello, hello_*, links, codec, connection,
   peers, compat at consensus head after 'Include the POSIX IO'); fix what fails. The first
   probe (261216-140553-eaa7f5) failed only on compat_test's missing completion/posix.h include.
1b. Regenerate the six A4 mutants at the final head (test/transport/mutant_commit.py) and submit
   each as --for A4 --fails-without; the plain tests as --for A1,A2,A3; verify --for A6.
2. Storage judge + A3 test (compat_test, a real directory hashed before/after).
3. membership.h encoder version + docs; then the Core wiring once the lead rules (Blocked on).

## Blocked on

The lead, on the file set (only item 5's wiring and the fuzzer wait; the rest proceeds):

1. **Item 5, the write-version knob, needs `include/consensus/core.h`.** Core authors every
   Configuration entry (`propose_membership`, core.h:1164; its own removals at :1892 and the
   Worker's at worker.h:918). R2 does not say how the knob reaches Core, and Xapiand raises its
   cluster level at run time, so the carrier is a design choice:
   - (a) Recommended: a host-wide setter, `Driver::write_version(v)` -> each Worker -> `Core::
     write_version(v)`, read by `propose_membership`; deterministic (set between steps on the
     owning executor). Files: core.h, worker.h, driver.h.
   - (b) Per request: `ChangeMembership::version` and a `change_membership` parameter; Core keeps
     the last one for the removals it authors itself. Files: core.h, driver.h (types.h is in).
   - (c) Static: a Core constructor option through `Worker::Scheduling`; a raise needs a reopen,
     which does not fit a live cluster-level raise. Files: core.h, worker.h.
   membership.h's half is in the set and is being built: `encode_membership(m, version)`.
2. **`fuzz/hello_fuzz.cc`** catches only `Corruption`; a named refusal (`Unsupported`,
   `HelloRefused`) would abort it. It needs one more catch, as journal-compat did (journal 6687fb5).
3. Question: item 6 names storage.h, but the checkpoint bundle (`RFTBCKP1-3`, checkpoint.h:70) and
   the closed state (`RFTCLOS1`, core.h:97) are stored too and read during recovery. Judge them
   as well (add checkpoint.h, core.h), or leave them to a later quest? Recommend: include them,
   since (1) already opens core.h.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
