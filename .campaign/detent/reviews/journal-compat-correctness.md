# journal-compat review: correctness

Commit: journal:16765166ad93e775f689062075b209effa149bba
Verdict: CHANGES
Date: 2026-12-14

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The approach (Format/Unsupported/judge in codec.h, one judge beside each reader, TurnLog::Deferred,
admit) is right and most cells hold. Three defects block: the A3 fragment rule breaks crash
recovery (the suite is red), Host::open changes the directory before an RFTW refusal, and the
framing judges after version-1 shape checks that lie outside its own envelope.

## Evidence I relied on

- 261214-165456-4c3777, the check suite at 16765166 (Release): **failed**, exit 8.
  `journal_turn_log` (FAIL: newest_turn_damage: unknown log fragment type or reserved byte) and
  `journal_turn_log_power` (3 FAILs, block 4096: seed 2 cut 118, seed 6 cut 54 second 6). Read whole.
- 261214-165420-2932b3, 261214-165422-25bab2, 261214-165424-b3e4e2: fails-without for
  compat_rftw, compat_manifest, compat_data_file; each exit 1 with the case's FAIL lines at its
  mutant (compat_rftw: "got nothing" and the directory changed). Accepted.
- The harness exits nonzero on a FAIL: host_test.cc `return failures ? 1 : 0`, shown by my probe
  job 261214-165937-a7028a (each failing case printed PROBE-FAILED from its nonzero exit).

## What I checked myself

Scripts in `.scratch/detent/review-journal-compat/` (home checkout); rerun them on the fix.

- `run.sh` + `review_probe.h` (job 261214-165937-a7028a, exit 1): adds six cases to host_test in
  its own slot and runs them through compat's `refuses` (named error by value, directory bytes).
  - probe_host_pending (P1a): RFTW0003 in loop 0 plus a `layout.pending`: FAIL, directory changed.
  - probe_host_leftover_log (P1b): RFTW0003 plus a generation-2 log: FAIL, directory changed.
  - probe_host_repartition (P2): RFTW0003 in loop 1 at a re-partition 2->1 and 2->3: pass.
  - probe_framing_shape (P3a-c): sealed STRLOG02 with byte 44 set, or a manifest count in a
    manifest-less stream: FAIL at the scan ("got nothing") and the record reader ("invalid log
    block header").
  - probe_stale_shard (P4): a covered (stale) shard at RJGT0002: pass, refused before removal.
  - probe_shared_manifest (P5): a closed shared group's table record at KRNZJMC3: pass, refused
    before the reopen, group stays closed, directory unchanged after the host's open.
- `fragment_rule.sh` (job 261214-170443-b31f36): the suite's two failing tests at the head with
  judge_fragment naming the header it refuses: every refusal is `[len 0 type 1 reserved 0]`; with
  the judge_fragment call removed both tests pass (11668 and 32928 checks).
- Read: every hunk of `git log main..16765166`; Journal::recover and recover_shared in full (judge
  before admit, admit before restore, replay, rewrite, sync); TurnLog::recover (read-only until
  start); Host::open; reclamation's ownership check; broad catches in include/journal (none absorbs
  Unsupported into damage); the fuzz harnesses (both accept Unsupported; framing's checks family
  and window).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | The A3 rule turns a legitimate power-cut tear into Corruption, so recovery fails. A fragment header straddles a sector boundary. The old shared sector (zeros after the previous turn) holds its length bytes, and the new next sector holds its type, so it reads as length 0, type 1, both sectors current. The same tear split 1/3 reads a wrong nonzero length, so the type/reserved rule can then fire on payload bytes. Turn-log fragments carry no CRC that would make "current sector" mean "one write". | Suite 261214-165456-4c3777 (journal_turn_log, journal_turn_log_power red); 261214-170443-b31f36 (`[len 0 type 1 reserved 0]`, both green without judge_fragment); `include/journal/turn_log_format.h` judge_fragment | Apply the rule only where a tear cannot produce the bytes, or narrow R1 item 1 for the turn log with Xapiand's lead (a design call). Tests: the two red suite tests, plus a case tearing a header at each split (1/3, 2/2, 3/1) across a sector boundary that recovers as a tear. |
| F2 | yes | defect | Host::open removes pending files, stale shards and other generations' logs before any loop's turn log is judged. An RFTW0003 log is then refused with the directory already changed. The doc's Host line claims judging only for the layout and shards. | 261214-165937-a7028a P1a, P1b; `include/journal/host.h` open(): `names.pending` removal, `load_table`, the `logs_` removal loop, all before the drivers' deferred recovery | Recover or read every loop's log of the stored generation before the first removal, for example TurnLog::read before `names.pending` is removed. Tests: P1a and P1b as compat cases (plus a stale shard beside an RFTW0003 log). |
| F3 | yes | defect | Framing runs `header_shape`'s version-1 rules before `judge_block`: bytes 44-55 must be zero under no_manifest, and a manifest-less stream may not carry a count. Ruling 2's envelope is bytes 0-35, the count at 56 and the CRC, so a sealed newer block that uses 44-55 or adds a manifest reads as damage or Corruption, never Unsupported. This holds at `scan` and in `RecordReader::enter_block`. | 261214-165937-a7028a P3a-c; `include/journal/framing.h` parse_header, RecordReader::enter_block | Find the CRC from the count alone (size within the block), verify it, judge, then apply the version-1 shape rules. Or freeze 44-55 and manifest presence in the envelope (docs and R1; the lead's call). Tests: P3a-c. |
| N1 | no | gap | The contributor's iteration regex `journal_(host\|framing\|turn_log\|journal)_test$` never matches the ctest names `journal_turn_log`/`journal_turn_log_power`, so F1 surfaced only in the suite. | job 261214-164418-71c4f7 spec | Run the turn-log tests in iterations that touch turn_log_format.h. |
| N2 | no | nit | A sealed newer manifest or layout larger than 64 KiB (`judged_manifest_size`, `judged_bytes`) reads as Corruption. The envelope table does not state that bound. | `journal.h` judged_manifest_size; `host_table.h` judged_bytes | State the bound in compatibility.md. |
| N3 | no | gap | No suite case covers a shared group's KRNZJMC3 record (P5 passes), and its refusal comes after Host::open has written its open records (the format table accepts that). | P5 | Adopt P5 as a compat case. |
| N4 | no | nit | compat_artifacts (KRNZART3, KNZSEAL2) has no fails-without mutant. A1 does not name it. | `test/mutants.py` | Optional mutant. |

## Not run

- The other A1-A3 mutant jobs (261214-165426..165448, 165454) were still queued; only the three
  above had finished. F1-F3's fixes change their code, so they rerun at the fixed head anyway.
- TSan and CI at this head; the iteration job 261214-164706-e17ea4 (queued).
- The held-group path of recover_shared with a KRNZJMC3 checkpoint record inside the turn log
  (only the closed-table path, P5).
- Whether F1's 1/3 split occurs in the suite's seeds. It is reasoned from the emitter's layout,
  not run; F1's fix test must cover it.
- Session title: I run as a subagent, not a titled session of my own.
