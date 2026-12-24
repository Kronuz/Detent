# rc5-release-candidate: journal history

## Round 4 class sweep (moved 2026-12-24)

Class for F2/F3 ("the docs state what the code does at the candidate"), sites checked in docs/USAGE.md
and docs/PRODUCTION_CONTRACT.md: USAGE.md:100-112 (`--managed managed.json`, founded default; matches
main.cc), :124-133 (`detent-agent.json` keys `managed_path`, `generation_dir`), :160 (F3, fixed),
:168-184 (F2, fixed; `address`/`port`/`hostname` defaults and IP-literal rule match
configuration.cc:119-121), :194 (`managed_path`, `generation_dir`), :196 (auto-start; `--system`),
:198 (managed bounds and fields: match configuration.cc:66-89 and config-effective.txt:559-585),
:212 (N2, fixed), :226-245 (reader image bytes: reader settings, not the authority image tag);
PRODUCTION_CONTRACT.md: no managed.json key, agent lookup or image/command tag claim (:47 and :69
are the reader's 500,000-key image size, not DTAIMG). Outside the set (release-blockers-main's F12 or
the lead's): README.md:326 (PATH), docs/mechanisms/authority-capacity-raise.md:7 and
docs/ONLINE_CAPACITY_ARCHITECTURE.md:13 (DTAIMG03), site guides/managed-delivery.md:159 (N2's
"version 2").

## D10 attempt 3 GitHub narrative (moved 2026-12-24)

D10 attempt 3 at the candidate Detent:9fa19485 (code as Detent:4cd68c07, main merged; attempts 1-2 at
Detent:7fa7d913 and Detent:d232bf65 superseded, Rulings 18 and D267). Dispatches at 9fa19485:
ci.yml 51617560753 (push run 51617525603 kept beside it), release-platforms.yml 51617566745 (suite=true),
release-install.yml 51617575905 (push duplicate 51617524909 cancelled), release-services.yml
51617583487, bottles.yml publish=false tag=v1.0.0 ref=9fa19485 51617588255, rpm.yml publish=false
tag=v1.0.0 51617592765. release-platforms 51617566745 passed (freebsd-suite green: F1, F8),
release-install 51617575905 passed; release-services' Build (macos-26) job 159545094429 cancelled with
no runner after 42 min queued, Build (macos-15) too (rerun 1 of 2 once the run ends); rpm 51617592765
passed. ci 51617560753: `ci / macos-x86_64` job 159551537743 failed test_authority_restart_wake
(test_restart_wake.cc:560, "default round 0 published 143 ms of storage for 198 ms of syncs in its
stop": 5 ms past its 50 ms tolerance on the hosted Intel runner). Not this branch's: the test and the
code it drives are main's, unchanged here (the diff from main is docs and tests/release); it passed
in d232bf65's CI. A timing flake for the lead: rerun once when the run ends. The push CI 51617525603
at 9fa19485 was cancelled (macOS legs), so the dispatch is the cited run.
Attempt 1 ended 17:30Z: bottles' three Bottle cells passed, its macOS merge job cancelled (no runner);
release-services' Build (macos-15, macos-26) cancelled with no runner, so its launchd legs failed
downloading binaries never built; ci's macos-arm64 and bindings-macos-15 cancelled (no runner).
Rerun 1 of 2 (`gh run rerun --failed`) of 51617560753, 51617583487 and 51617588255 at 17:31Z.
Attempt 2: bottles 51617588255 passed (merge job green); ci's macos-x86_64 passed (the restart_wake
miss was a flake) and macos-arm64 passed, bindings-macos-15 cancelled again (no runner): rerun 2 of 2
at 18:05Z; attempt 3 passed: ci 51617560753 green. release-services attempt 2: Build (macos-26),
ubuntu, rc.d (FreeBSD 14), the three systemd legs and launchd authority and relay (macos-26) passed;
Build (macos-15) cancelled again (no runner), so its launchd legs failed on the missing binaries, and
launchd agent and prepare-runtime (macos-26) cancelled (no runner). Rerun 2 of 2 at ~18:35Z; past it,
the leg is the lead's.
