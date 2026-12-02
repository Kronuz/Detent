# relay-service-test-flake review: correctness

Commit: 697b2b7f171a6a5e3064a76ef153b0929f6eb0ba (the code is that of 05b3e2da; the later commits add only journal lines)
Verdict: APPROVE
Date: 2026-12-02

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

This is a re-review of round 2 (9094f4e9..05b3e2da, test only: `settled()`, `start_c()`, the
`refused` count, the never-void mutant). Round 1 (the 404 retry, alpha 1) was approved at 9094f4e9
and its code is unchanged; its notes N1-N4 stand.

## Evidence I relied on

- 261201-235000-e8d123 (failed, as reported): relay-c.log has two failed syncs, at 40.920 with the voter's own 503 (`{"authority":...,"error":"not_ready"}`) and at 41.123 with `gated`'s 503. Relay A's sync failed at the same moment with the voter's 503. That supports the diagnosis: the voter itself stopped serving as C started.
- 261202-005359-f84ad0 (done, exit 0): at the fix, with the election probe, "C attempt 1 void: the voter refused 4 requests; ... sync_failures 4", then the whole test passes (D9, A5 reached). The command exits 1 unless "C attempt 1 void" is in the log.
- 261202-005403-2615ac (fails-without, exit 1): at the never-void mutant, the test fails with `AssertionError: relay C failed a sync on a source that refused: {... 'sync_failures': 4 ...}` (slot `.scratch/mutant-void.log`). The command exits 127 unless that message is present, so it fails at :890 and nowhere else.
- 261202-005351-c75692 (done, exit 0): A2 half a, 25 of 25. No run voided an attempt (no "void" in the slot's loop-a-*.log).
- 261202-005406-e6a687 (done, exit 0): the suite at b833c64f (same code). The round-1 G2 gap is closed.

## What I checked myself

Scripts are in `.scratch/detent/review-relay-service-test-flake-correctness/` in the home checkout. Rerun each with `campaign job submit --quest relay-service-test-flake --slot review2-relay-service-test-flake --build <the quest build> --force -- bash <script>`.

- R1, 261202-010352-fb802a (`r2_relay_regression.sh`, exit 0). A relay regression on a stable cluster: NamespaceRelay::sync gives up after the first refusing source (it still skips it). C's first sync fails on `gated` alone (`/v2/history/layouts answered 503: {"error":"not_ready"}`, the proxy's body), the voter answers, `refused` stays 0. The test fails at :890 with `sync_failures 1`, and no attempt is void.
- R2, 261202-010354-46644e (`r2_persistent_refusal.sh`, exit 0). The election probe fires on every attempt. Attempts 1, 2 and 3 are each void (refused 4, sync_failures 4, each from an empty mirror: syncs 1, fetched_files 12). The test then fails with "relay C met a refusing voter in each of 3 attempts". Voids are bounded, and the restart path works.
- 261202-010035-ab2797 and 261202-010037-fdb710 (exit 125) are R1 and R2 on slot `review-relay-service-test-flake`, which failed at source preparation (T1). They ran no test.
- Code read:
  - test_relay_service.py:141-142 (`refused` counts only the voter's own forwarded 503 `not_ready`; `gated`'s own 503 is answered before forwarding, :94-100)
  - :421-434 (`settled()`), :436-468 (`start_c()`), :890 (the check, unchanged)
  - service_runtime.cc:643 (`serving()` is `worker().ready() && leader_alive()`), :756 (health `ready` is `serving()`), :1607-1611 and :1948-1951 (the only two `not_ready` answers in src/detent_authority, both `!serving()`)
  - http_upstream.cc:312-315 (a layouts 503 is `UpstreamBehind`), namespace_relay.cc:339-345 (each source once per sync, then the sync throws)

Answers to the lead's questions:

1. It is a precondition failure, observed rather than assumed. The voter answers 503 `not_ready` only when `!serving()` (service_runtime.cc:1609, :1951), which depends on its own worker and leader liveness, never on the request's contents. So the relay cannot make the voter refuse except by loading it until it loses its leader. The witness is outcome-independent: an attempt is void whenever the voter refused, even one with `sync_failures == 0`, so it is not a retry until pass. A relay that wrongly fails syncs while the voter answers is not voided (R1). A persistent refusal, of any cause, fails after 3 attempts (R2). What it can hide: an intermittent relay fault that coincides with an election on attempts 1 or 2 and does not recur. Elections at C's start were 1 run in 100 (journal tally) and 0 in c75692's 25 (N5).
2. Yes, and by value. `settled()` requires every voter's health `ready` true and one distinct `term` value. Health `ready` is the same `serving()` predicate whose negation produces the 503 the void detects (service_runtime.cc:756), so the precondition and the witness are one predicate, checked before and during. A voter that does not answer gives `{}`, which is not ready. In e8d123's log the voters were at terms 2 and 3, ready False, so `settled()` would have waited. `settled()` cannot prevent an election that starts after it, which is why the void exists. It has no fails-without of its own; it only makes voids rarer (N6).
3. Yes. 2615ac fails at :890 on the message, with `sync_failures 4`, and f84ad0 voids attempt 1 and passes. R2 shows the same voided attempt's mirror (`sync_failures 4`) and that each restart starts empty.
4. Yes, in substance. RELAY.md:64: upstreams are "read in turn; a failure, a `503`, or an answer older than the mirror moves to the next". RELAY.md:66: "each failed sync in a row doubles it". RELAY.md:97 reports `sync_failures`. relay-mirror-wait.md:49: "a refusal (503, 403): reads past that source (`skip`) and syncs; a failed sync backs off". relay-mirror-wait.md:58: a voter "Cut off from its leader" answers "503 `not_ready` once it knows no live leader", and the relay "reads past it at once". The code makes one pass over the sources per sync (namespace_relay.cc:341) and fails the sync when all refuse. A5 relies on that count (`failing("d", 2)`, test_relay_service.py:826 and :851-852). Neither doc says in one sentence that a sync whose every source refuses fails and counts in `sync_failures` (N7).

D152: the check `sync_failures == 0` is unchanged and exact on the attempt that counts. The void discards whole attempts on a witness of the precondition, not on their outcome, and is bounded. I do not read it as a loosened check.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N5 | no | nit | The void is per attempt, not per failure: an attempt where a relay-caused sync failure and a voter refusal coincide is voided. A deterministic fault still fails (R1, R2); only an intermittent one that coincides with an election, about 1 run in 100, and then does not recur, could pass. | test_relay_service.py:458; R1 fb802a; R2 46644e | Owner's call: keep it; or void only when every failed sync is a 503 (for example `lagging.refused` counted on layouts requests and at least `sync_failures`). |
| N6 | no | nit | `settled()` has no test that fails without it. The guarantee rests on the void (2615ac); `settled()` only makes voids rarer. | test_relay_service.py:421-434 | None needed. |
| N7 | no | nit | RELAY.md and relay-mirror-wait.md imply but never state that a sync tries each source once and, when every source refuses, fails and counts in `sync_failures`. A5 and this test rely on it. | RELAY.md:64,66; relay-mirror-wait.md:49; namespace_relay.cc:341 | One clause in RELAY.md's `upstreams` row. |
| T1 | no | nit | Tool: slot `review-relay-service-test-flake` has a `.git` gitfile pointing at a pruned worktree (`.git/worktrees/review-relay-service-test-flake`), so every job there exits 125 at checkout. Not this quest's. | 261202-010035-ab2797 state.json note | Lead: report to campaign-v3. The slot preparation should recreate a dangling worktree. |

Round 1's N1-N4 are unchanged (the code they name did not change). G1 is waiting on e8a152, and G2 is closed by e6a687.

## Not run

- A2 half b (261202-005355-e8a152) and the test_http_upstream rerun (261202-005433-7c2cbd) were queued at this review. Land waits for them.
- CI at the head (run 46845684845 was in progress), sanitizers, Linux.
- An intermittent relay fault coinciding with an election (N5). I argued its rate from the tally and did not construct it.
