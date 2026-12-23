# authority-founding review: design

Commit: fb213371d7444291e03f9f2554deae1373d0569f
Verdict: APPROVE
Date: 2026-12-22

Scope: the converge ruling (class: a test snapshot that walks a directory a running authority
writes) and its fix at 6b22ab25, `git diff d172754d fb213371`.

## Evidence I relied on

- `git diff --stat d172754d fb213371`: only `tests/detent_authority/test_founding.py` and the
  journal change. Product code is the approved d172754d's.
- The correctness review's F14 and F15 rows for the race and its sites.

## What I checked myself

Probe 261222-222712-b56b7c (`.scratch/detent/review-authority-founding-design/probe.sh` with
`live_state.py`, macOS, at fb213371): founds and runs one authority in a fresh HOME and polls S for
20 s. It fails if S holds a top-level name outside `authority`, `authority.history`, `founded`,
`.founding`, or if S/founded changes while the authority runs. It also prints which directories
under S vanish while it runs, then runs test_founding.py 5 times and fails on any failed run.
The first submission, 261222-215426-0b4919, failed in the probe itself: it found no interpreter
because its CMakeCache lookup missed the `:FILEPATH` type, so every run exited 127. None of the code
ran. The fixed script is the one in this directory.

Result, 261222-222712-b56b7c (exit 0, Python 3.15.2): over 337 polls in 20 s, S held only
`authority`, `authority.history` and `founded`, and C held only `state`. No directory under S
vanished, the walks raised no error, and S/founded's 8 files did not change. test_founding passed
5 of 5 runs with 190 PASS and 0 FAIL each. Without traffic, `authority.history` held only `format`
and `layout`, so this window exercised the listing, not seal churn; F14's CI log covers seal churn.

Every site in the four files, at fb213371:

| Site | Walks | Live writer | Verdict |
|---|---|---|---|
| test_founding.py:426/429 | C, pruning `state` | none in C (on macOS S is C/state, pruned) | closed |
| test_founding.py:512/515 | S minus the four names | the authority, in the four names only | closed (probe gates the list) |
| test_founding.py:260/265 | S/founded | none: no writer after the rename | safe (probe gates it) |
| test_founding.py:206 (`founded_whole`) | S/founded, rglob + lstat | none, as above | safe, not in the ruling (N1) |
| test_founding.py:249 (macOS) | HOME rglob, S included | authority.history seals | safe, not in the ruling (N1) |
| test_founding.py:449/455, 557/562 | S | none: refused starts, a killed twin | closed |
| test_founding.py:698, 759 | S/.founding, home-b, top level only | none: a held or refused start | safe |
| test_founding.py:156 (`close`) | the case root | none: after `stop()` | safe |
| test_founding_container.sh:60/65, 122/129 | /var/lib, /srv/states | none: refused starts | safe |
| test_founding_container.sh:83, 88 | S/founded, /etc/detent | system authority, which writes only /var/lib/detent/authority* | safe |
| test_founding_container.sh:104/111 | S/founded | none: both trees taken after `stop` | safe |
| test_state_door_container.sh:43/46, 62/64 | the named dirs | none: every `expect` and `probe` is a refused start or a door probe; the one live authority (:182-190) is never walked | safe |
| test_state_door.cc | no walk (fstat/stat only) | none | n/a |

The skip list comes from the code: founding creates `S/.founding` and renames it onto `S/founded`
(`founding.cc`); the store opener creates exactly `options_.directory` and that path plus `.history`
(`service_runtime.cc:926-931`, `kStores` at `founding.cc:36`); the format stamp and seals live inside
`authority.history` (`service_runtime.cc:259-270`, `history.cc:16`). The pid and log files go to
`--runtime-dir` (`main.cc:378,405`), outside S. The probe checks this list empirically.

Strength against d172754d (D152):

1. C's files: on Linux C has no `state` and both versions compare all of C. On macOS the old
   `startswith("state")` dropped any name with that prefix; the new code drops `state` alone. This
   is equal or stronger.
2. Agent-producer: d172754d compared only the `agent*` and `producer*` entries. Now it compares S's
   own entry and everything else in S except the authority's four names. This is strictly
   stronger, and every entry the case plants is still compared.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| N1 | no | gap | this branch | The ruling's site list leaves out two walks beside a running authority. One is `founded_whole`'s rglob and lstat of S/founded (:206). The other is the macOS `case.home.rglob("*")` (:249), which walks all of S while the fresh authority seals. Neither can flake. S/founded has no writer, and the probe gates that. :249 keeps names only and drops S's; pathlib's rglob swallows OSError on 3.13+, and on 3.12 only a directory that vanishes mid-walk can raise. The probe prints whether any directory under S vanishes. | test_founding.py:206, :249; probe 261222-222712-b56b7c | Optional: build :249's set with `os.walk` pruning `state` below C, so every walk beside a live authority uses the same prune. | no walk of S beside a running authority | "" |
| N2 | no | nit | this branch | The ruling cites line numbers from an earlier head (:253/258, :419/422, :442/448, :549/554, :504/507). At fb213371 these are :260/265, :426/429, :449/455, :557/562 and :512/515. | `git -C <worktree> show fb213371:tests/detent_authority/test_founding.py` | Cite the head's lines in the next ruling. | | "" |

## Not run

- Linux: the probe runs on macOS only. Linux's S is `~/.local/state/detent`, outside C, and the
  agent-producer list is the same code path. CI at fb213371 (running) covers it.
- No deterministic fails-without for the race. It is a timing flake (F14), and the probe's 5
  repeats are a sample, not a proof.
