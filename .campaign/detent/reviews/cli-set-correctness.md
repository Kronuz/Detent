# cli-set review: correctness

Commit: 4191a09413132110c7223828e1d3fcff2d1bcca6
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

All at Detent:4191a094 (code at Detent:079dd28b); branch head Detent:73180afd adds journal lines only.

- test_set 261223-022758-13a658 (passed) and its mutants 261223-022800-1b6c09 (retry dropped:
  `identity_conflict` and `applied` where the resend belongs) and 261223-022802-82cec9 (state by
  path: the planted S written into): both killed by the test, so the retry and the R2 check are
  load-bearing.
- Suite 261223-022821-104b77 (265 of 265), release goldens 261223-022817-81acfe, door census
  261223-022815-c8ad6e against Detent:1d2a820a's 261223-022804-a22257: A4's rows hold on macOS.
- A2 261223-022819-e058d1: `detent get` median 7121.9 us at main, 13351.6 us at head, 7114.9 us at
  main again (+87.5% against an A/A spread of -0.1%).
- CI at Detent:a305652e (same code): CI 51286811901, RPM 51286811227, Docs 51286811243, all red.

## What I checked myself

Scripts under `.scratch/detent/review-cli-set-correctness/` in the home checkout (`run.sh` builds
and runs `probe.py`; `startup.sh` times copies of A2's two binaries).

- Probe 261223-023830-791c63 (failed, on purpose, at `wedge`), on test_set.py's fixture:
  1. wedge: a 300 KiB definition gets `HTTP 413 Payload Too Large` and is kept; the next two
     ordinary sets each exit 1 resending it (finding F4).
  2. contention: 12 twins held at the `door` hook and released at once, first on 12 keys, then on
     one key: all 24 exit 0 with no error status, and the 12 distinct-key revisions run 2-13 with no
     gap. The flock and lock-follows-rename serialize them.
  3. storm: 40 sets of one key, each SIGKILLed after 0-80 ms (40 of 40 killed in flight), each
     followed by a rerun: every rerun exits 0 with no `out_of_order`, `identity_conflict`,
     `result_unavailable` or unparseable state, get reads 40, and a last set is
     `no_change revision=40`: each value applied exactly once.
- Startup split 261223-023932-1d2dda (strict, 500 runs each, medians): main `--version` 6.57 ms;
  main `--version` with `DYLD_INSERT_LIBRARIES=libssl.4.dylib` 13.55 ms; head `--version` 14.40 ms;
  main get 7.15 ms; head get 12.83 ms. `--version` exits before any setting is read, so get's path
  adds nothing: about 7 ms of the ~7.8 ms is dyld loading Homebrew's `libssl.4` and `libcrypto.4`
  (`otool -L`: main links neither), and the rest is the new static initializers. `__init_offsets`
  grows from 2 to 11 entries: `_GLOBAL__sub_I_producer.cc` and asio's inline variables, three of
  which construct `asio::ssl::detail::openssl_init<true>`.
- By reading:
  1. Exactly once. `producer.cc` saves the open (`:442-445`) and each transaction (`:464-477`)
     before sending them; a save writes, fsyncs (`F_FULLFSYNC` on macOS), renames and fsyncs
     `S/producer` (`:224`), so a kill or a power loss leaves the old file or the new one, whole. The
     resend is byte for byte, and the authority returns a retained same-content retry's original
     result (`state.cc:293-303`), so a kill at `persisted`, `answered` or `resent` applies once.
     An acknowledged value is saved before it is printed (`:485-487`).
  2. N2 is not repeated: `producer_directory` (`:243-255`) checks the opened `S/producer`'s owner and
     mode before anything is created in it, and the state file is checked after its lock
     (`:165-171`). N3 is not repeated: producer.cc calls no `fchmodat`, and `provision_directory`'s
     one `fchmodat(AT_SYMLINK_NOFOLLOW)` (`directory.cc:91-94`) runs only when the umask clears the
     owner's bits, which `umask(077)` (`:413`) rules out.
  3. Credentials. All three sources go through `load_credential`, so through
     `read_private_configuration` (`O_NOFOLLOW`, owner root or the effective user, no group or
     other access, one link, at most 1 MiB). A named source that is absent or refused exits 1
     naming it, with no fall-through (`main.cc:184-186`; test_set's "DETENT_PRODUCER_CONFIG over
     producer_path"). Every refusal exits 1 through `main`'s catch (`main.cc:646-649`), and 75 comes
     only from `refusal` for an unknown outcome (`producer.cc:372-376`).
  4. The container script checks values: exact messages and before-and-after snapshots, not exit
     codes alone. Two of its four checks fail in CI (F1).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | `detent set --system NAME DEFINITION` is refused with "set requires a knob name and a definition", because `check_set_args` wants NAME first (`main.cc:151-152`). That is the exact command `detent set` prints as its own remedy (`main.cc:200`), and the design's operator line (`quickstart-zero-config.md:392`) uses the same order. Fixing only the container script leaves the printed remedy failing. | RPM 51286811227, producer job: `FAIL alice's detent set --system` and `FAIL root's --system set`, both with that message | Option 1: take the two positionals wherever they appear, with flags before or after them. `get` would then want the same rule, so one shape serves both. Option 2: print and document `detent set NAME DEFINITION --system`, and fix the container script and design line 392 to match. The test is the container's two rows, plus a test_set.py case that runs the remedy line `no_credential` prints and gets past argument parsing. | CLI argument order | |
| F2 | yes | defect | this branch | Every `detent get` pays about 6 ms (+87.5%) to load OpenSSL. dyld maps `libssl.4` and `libcrypto.4` and runs their initializers and asio's `openssl_init`, though get never uses TLS; `--version` pays the same. | A2 261223-022819-e058d1; split 261223-023932-1d2dda (main `--version` 6.57 ms, with OpenSSL inserted 13.55 ms, head `--version` 14.40 ms, head get 12.83 ms) | Keep TLS out of the image that `get` loads. Recommended: `detent set` execs a sibling producer executable (for example `libexec/detent/detent-set`, built from producer.cc and main's set half), so `detent` links nothing new and `set` stays the command (D241); the set path pays one more exec. Not enough on its own: statically linking OpenSSL drops the dylib load but keeps the 11 initializers and the 1.6 MB image (measure it if chosen). The test is a check that fails now: `detent`'s load commands (`otool -L`, or `readelf -d` NEEDED on Linux) name no libssl or libcrypto, and its `__init_offsets` count stays at main's. A2 is then rerun, with head within the A/A spread. | get's startup cost | |
| F3 | yes | gap | this branch | CI is red at the reviewed code. Linux: `test_release_config_effective`, `config_selftest` and `harness_selftest` fail on row `set/--system`'s `process.state_dir` (`/var/db/detent` recorded on macOS, `/var/lib/detent` on Linux). Docs: `check_docs.py` reports 9 private-file reads against READS' 8, `0700` and `077` outside the file-permissions table (`producer-state.md:27,29`), and two unlisted gaps, `config producer_path` and `flag --producer`. The lead's note in the journal names the first three, not the two gaps. | CI 51286811901 (linux-tsan, linux-asan-ubsan); Docs 51286811243 | Normalize the row per platform, as the other rows do. Add load_credential's read to READS, and move the modes into the table or point to it. Document `producer_path` in the configuration reference. Either give `--producer` a meaning or drop its name from `load_config`'s table: no command accepts it (`check_set_args` and the agent's `check_args` both refuse it). The test is CI green at the fixed head. | CI green (A5) | |
| F4 | yes | defect | this branch | A request the authority refuses with 413 (a body over `request_bytes`, 256 KiB by default and lower when configured) is classified `kept` (`producer.cc:356`). Every later `detent set` sends it first and exits 1 (`:425-428`), so the producer is wedged until the operator raises the authority's limit or deletes the state file, which loses the session (session_fenced, then a new producer name). The authority rejects a 413 body before parsing it (http `connection.h:264-266`), so nothing was proposed; the case is the same as 400's, which clears the request. | Probe 261223-023830-791c63, `wedge`: the 300 KiB set exits 1 with HTTP 413 and is kept; two later ordinary sets each exit 1 `the request left in flight (sequence 1): HTTP 413` | Treat 413 like 400: clear the request, leave the sequence unchanged, exit 1 naming the bound. Add a row to the lifecycle table. The test is a test_set.py case (the probe's `wedge`, or an authority with a small `application_limits.request_bytes`) in which the next set publishes, with a fails-without mutant that maps 413 back to `kept`. | terminal-outcome classification | |
| N1 | no | nit | this branch | DEFINITION's position is scanned for flags: `has_flag` and `arg_value` (`main.cc:174,184`) see `detent set a:b --system` as system mode, and `detent set a:b --producer --system` as a credential named `--system`, and both are refused for that reason before the definition is. | `main.cc:146-186` | Scan only args[2..] for flags, which F1's option 1 does anyway. | CLI argument order | |
| N2 | no | nit | this branch | On any status reply the local `sequence` advances (`producer.cc:430,483`). But `out_of_order`, `identity_conflict`, `result_unavailable`, `unknown_session` and `session_fenced` do not advance the authority's high-water mark (`state.cc:286-307`). Today they arise only on a dead session or a sequence already consumed, so nothing is lost, and the storm and contention probes saw none. | `state.cc:286-307` | Advance only on `applied`, `no_change`, `conflict`, `capacity` and `exhausted`, or say in producer-state.md why the rest are harmless. | terminal-outcome classification | |
| N3 | no | gap | this branch | The rocky 8 container runs only refusals: no `detent set` there creates `S`, `S/producer` and the state file on glibc 2.28. N3 is settled above by reading, not by a run there. | test_set_container.sh | Add a happy-path set as a login user to the container. packaging-first-run's e2e (D251) may carry it. | glibc 2.28 creation path | |
| N4 | no | gap | this branch | A2 and the split were measured on this host only (macOS x86_64, Homebrew OpenSSL dylibs). The RPM's linkage and cost on Linux are unmeasured. | e058d1, 1d2dda | Rerun A2 on Linux after F2's fix. | get's startup cost | |
| N5 | no | nit | this branch | A state file that fails to parse exits 1 with "is not a state file" and names no remedy (`producer.cc:193-194`). | `producer.cc:193` | Name the remedy that session_fenced names. | refusal messages | |

## Not run

- `sudo -u detent detent set --system` against a running system authority (packaging-first-run's e2e, D251).
- A power-loss model of the save (only SIGKILL: the storm probe). The fsync order is checked by reading.
- Linux timing of `detent get` (N4).
- I am a subagent, not a session of my own, so the session-title rule does not apply.
