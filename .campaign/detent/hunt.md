# detent: hunt list

Exploration targets for the next batch (the skill's SKILL.md, "Exploration batches"): review
follow-ups, non-blocking findings, a benchmark's losing rows, small bugs. The lead keeps it: one
row per target, with the evidence that names it (a job, a review finding, a commit), the files to
start in and their repository. Status is `open`, the quest working it, or `closed: <why>`;
`campaign status` counts the open rows.

| Target | Evidence | Start in | Repo | Status |
|---|---|---|---|---|
| consensus_transport_idle fails 3 of 3 on Apple M4: idle connection end by the fit at loops 4 is 49290-49868 B, limit 49152 (loops 1 passes at ~47.9 KB) | flake sweep msg-777 (OpenSSL 4.1.1 and 3.5.10); not reproducible on this Intel host, and CI's arm64 runners are M1 (Virtual); owner msg-829 c | bench/transport_idle.cc:717, ctest `cost --quick` | consensus | open |
| consensus_transport_seeds_rate aborts 1 of 3 under parallel ctest on Apple M4: seeds_test.cc:576 `gap >= 90ms && gap <= 150ms + lagged` (14 datagrams in 1.5 s, lag 1 ms) | flake sweep msg-777; 1 of 50 beside 4 burners here, job 261202-192421-ead3f8; owner msg-829 c | test/transport/seeds_test.cc:576 | consensus | consensus-seeds-rate-flake-2 |
| consensus transport flakes on macos-x86_64 CI: rpc_host_fetch, stalled-peer, groups_fetch-alongside-* | about nine failed CI runs 2026-11-24..12-02 (flake sweep msg-777); groups fetch-alongside red on consensus main macOS x86_64; owner msg-829 c | test/transport/rpc_host_test.cc, test/transport/groups_*_test.cc | consensus | open: not reproduced on this Intel host, 20 of 20 each on main (261206-223617-2e38bf); CI-runner only |
| Unsequenced random draws in Detent: one seed draws different cases on gcc x86_64 and clang/arm64 (call-argument order) | flake sweep msg-773, fixed elsewhere on fix/one-draw-per-statement; owner msg-829 c | tests/detent_authority/test_history_layout.cc:465, tests/detent_testing/test_pack_scrub.cc:233, tools/w5/logger_transcript.cc:217 | Detent | closed: quick fix Detent:10d68cfa (CI 47760969876 green) |
| Unsequenced random draw in journal | flake sweep msg-773; owner msg-829 c | test/turn_buffers_test.cc:528 | journal | closed: quick fix journal:52b10cb (CI 47760673298 green) |
| test_http_upstream "no park": A's seal reached B in 1705 ms, bound 1500 ms (test_http_upstream.cc:1071), under ctest -j4 on main | backlog flake hunt 261202-181153-dfed30 (1 of 3 Detent suites on main; the other two passed) | tests/detent_relay/test_http_upstream.cc:1064-1071 | Detent | open: not reproduced, 30 of 30 on main beside a parallel load (261206-223613-5c5730) |
| Plain-mode found costs ~84 ms (4 device flushes) where 3 only order writes; ordering points might bring it near 21 ms (unmeasured), owner's call on the durability mechanism | found's durability re-review N9 (reviews/journal-found-power-atomic-durability.md); cost jobs 261206-220831-2eae16 (before 1.10 ms) and 220827-30a428 (after 83.8 ms) | journal src/ found path, docs/mechanisms/group-lifetime.md | journal | open |
| consensus simulation's committed-membership invariant compares each node with its own durable log, so a stale base after an install (F1) passes it: 443 forced installs over a non-founding base, mutant install-keeps-base survives (261207-131111-2e1ae4); an oracle of the group's committed configuration would catch it | consensus-committed-membership review F3, lead | test/simulation_test.cc | consensus | open |
