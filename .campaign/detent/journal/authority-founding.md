# authority-founding: journal

State: waiting on jobs 261222-182602-6a3cbb 261222-182616-4fa528 261222-182621-0a71e6 261222-182626-c52327 261222-182630-d5d43d 261222-182635-fb0da5 261222-182639-0d22fe 261222-182643-242e2b 261222-182648-2d1cc0 261222-182652-43e3fa 261222-182657-0163f9 261222-182703-07e6c7 261222-182708-eef074 261222-182714-14050f 261222-182721-6c3db5 261222-182727-1e45f0 261222-182733-9bd6c1 261222-182739-6a325c
Quest: .campaign/detent/quests/authority-founding.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 2 (fix): correctness review CHANGES at d691c669 (`.campaign/detent/reviews/authority-founding-correctness.md`).
  Code at 477f3378, mutants and docs at a55b0847. Local, quiet light: full test_founding 190 PASS;
  each of the 13 mutants killed for its own reason (`.scratch/authority-founding/mutants/loop.sh`,
  `full.sh`; door_unchecked by planted's new SIGKILL, in_place by two-starts); docs check clean.
- Round 1 code at 55dae7d2: founding.{hh,cc}, main.cc, config.cc's candidate, consensus pin 7c51134,
  test_founding.py, test_founding_container.sh, rpm.yml's founding job, mutants.

### Findings, round 2

| Finding | Fix | Test (value) | Mutant |
|---|---|---|---|
| F1 (blocking) | `abandon`: hook `founding-failed`, then (held and not renamed) `remove_held` + sync S, then release | failed-cleanup: first start fails at its first write (RLIMIT_FSIZE 1, SIGXFSZ ignored), held at founding-failed: flock still held; second start not at founding-locked; then founds whole | released_first |
| F1 class site: removal without the lock | only a start that held the lock on the named inode removes; `remove_held` unlinks only while the name is that inode | refusals: S/.founding a link, a file, a 0777 leftover: 78 naming it, S byte-identical | removed_unlocked |
| F1 class site: step 4's removal | `remove_held` (by inode) | recheck: the refusing holder leaves no S/.founding | (in unrechecked's run) |
| F10 flock | (kept) | lock: S/.founding flocked at founding-locked; a second start waits, then runs from S/founded | unlocked |
| F10 inode recheck | (kept) | recheck: second start opened S/.founding (`founding-opened`, a new phase) before the holder refused and removed it: founds on a fresh one | unrechecked |
| F10 leftover emptying | (kept) | leftover (existing) | leftover_kept |
| R2 descriptor check | (kept) | planted: also SIGKILL at founding-staging, so only a provisioning refusal passes | door_unchecked |
| F10 sync of S | (kept) | none | none: unobservable without power loss |
| F3 | step 3: at most 50 tries, 100 ms apart, then 78 naming S/.founding | retargeted: HOME a link retargeted at founding-staging: 78 naming S/.founding, nothing written where it leads | unbounded |
| F2 | (behavior existed) | refusals: link and file rows | removed_unlocked |
| F4 | state-door.md's start column: user mode founds, --system 78 naming S, own S founds/runs/78 | docs | - |
| F5 | (behavior existed) | container: --system, /var/lib/detent absent: 78 naming it, /var/lib as before, no /run/detent | CI rpm.yml founding job |
| F6 | config_error under the lock goes through `abandon` too | recheck (step-4 refusal leaves no S/.founding) | - |
| F7 | settle compares `absolute(...).lexically_normal()` both sides | none: the skipped sync is unobservable | - |
| F8 | a main file in S/founded: link refuses "a symbolic link", other kind "not a regular file", regular runs | refusals: S/founded's main file a link | - |
| F9 | explicit absent --config asserts exit 1 and its text; the fresh founding's log has no expiry warning | status, expiry | - |
| F11 | (behavior existed) | acl-deny (macOS): an own S with `everyone deny delete,add_file` founds whole | - |

Class (F1): S/.founding is emptied, renamed or removed only by the holder of its lock, on the
inode S names. Sites: step 3's retry (releases only), step 4 (remove_held), step 5 (handle),
step 8's rename, the failure path (abandon), a failure before the lock (nothing).

### Verifiers a founded leaf meets (N1)


Probe `.scratch/detent/authority-founding/curl_verifiers.sh` (macOS 15, run under `quiet light`):
a P-256 CA of ten years, leaves of ten years and one year with the founded SANs, served by
`openssl s_server`, fetched by `/usr/bin/curl --cacert ca.pem`.

| Verifier | Where | Library | Ten-year leaf |
|---|---|---|---|
| The agent's managed source (`detent get`, `detent-agent`) | `src/detent_delivery/configuration.cc:147-148`, `namespace_session.cc` | OpenSSL (asio::ssl, `reactor::tls::configure` Role::Client) | accepted (no validity cap) |
| `detent-authority --status` over HTTPS | `include/detent_transport/https_client.hh:50-51`, `main.cc:265-277` | OpenSSL | accepted |
| `detent set` (C4, `http::client_tls`) | C4's `producer.cc` | OpenSSL | accepted |
| The relay's upstream (when an operator points a relay at the founded authority) | `src/detent_relay/configuration.cc:125-128,229` | OpenSSL | accepted |
| Peer TLS (voters) | not used: a founded authority is a single voter | OpenSSL | n/a |
| macOS `/usr/bin/curl --cacert` (default backend LibreSSL 3.3.6) | an operator's curl, release 1's QUICKSTART.md:69 style | LibreSSL | accepted (probe) |
| macOS curl with `CURL_SSL_BACKEND=secure-transport` | same | Apple SecTrust | refused, `RecoverableTrustFailure` (probe); one-year leaf accepted |
| Apple `security verify-cert` / SecTrust (Safari, URLSession, Chrome on macOS) | the lead's job 261222-024224-b987a6 | Apple | refused as server and client ("exceeds maximum temporal validity period"); one-year accepted |
| Linux curl (OpenSSL or GnuTLS), Python `ssl` in the tests | Linux CI, the tests | OpenSSL / GnuTLS | accepted (no cap for a private root) |
| The quick-start page (C6) | `detent set`, `detent get` only; no curl, no browser | OpenSSL | accepted |

Every verifier Detent ships is OpenSSL. Apple's native verifier is met only by an operator's own
tool on macOS (a browser, Swift/URLSession, curl forced to SecureTransport), and it refuses any
TLS server leaf over 825 days.

## Next

1. Read each job's log whole when it ends (`/Users/kronuz/.scratch/campaign/jobs/<id>/a1/log`): each
   fails-without killed for its own reason; CI at cb020e1c (pushed) green, rpm.yml's founding job
   with the F5 row. Then `campaign accept authority-founding correctness --confirm F1=261222-182621-0a71e6 ...`
   is the lead's.

## Blocked on

Nothing.

## Messages

- msg-1475, msg-1478 (file set, N1): answered by D248 and D249; every file asked for is in the
  set.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | plain test_founding 261222-182616-4fa528; fails-without released_first 261222-182621-0a71e6, unlocked 261222-182626-c52327, unrechecked 261222-182630-d5d43d, leftover_kept 261222-182635-fb0da5, removed_unlocked 261222-182639-0d22fe, unbounded 261222-182643-242e2b, door_unchecked 261222-182648-2d1cc0, founded_nonempty 261222-182652-43e3fa, in_place 261222-182657-0163f9, link_followed 261222-182703-07e6c7, lost_ignored 261222-182708-eef074, parse_lookup 261222-182714-14050f, read_order 261222-182721-6c3db5, test_state_door root_line 261222-182727-1e45f0; the container half (F5 included): rpm.yml's founding job, CI at cb020e1c |
| A2 | suite 261222-182602-6a3cbb |
| A3 | census against main's 261222-172839-dadf55: 261222-182733-9bd6c1; release goldens 261222-182739-6a325c (no new operator input: new refusal texts only, under founding's row) |
| A4 | CI at the landed commit |

## Result

<When the round's jobs pass.>

## Rulings I made


1. parse keeps the no-file start's refusals that release 1 and the door have (root R1, an S that
   cannot be located or searched, a foreign S); founding (in run) takes only the rows where it may
   found, an own S or none (ENOENT). One place per row; state-door's tests keep meaning. Founding
   reads S again itself (a race since parse is refused as there), and its provisioning call
   refuses root regardless (the door's R1).
2. Founding's lock is completion's directory owner lock on S/.founding's PosixIO; the PosixIOs are
   opened by path and tied to the door's descriptor by inode (`io_at`), so a name swapped after
   the check fails the founding instead of redirecting it.
3. config.hh holds `kFoundedDir` and `kFoundedMain`, which config.cc's candidate and founding.hh
   both use; founding.hh keeps only `kStaging`.
4. Founding sets umask 077 from the provisioning call on and sets S/.founding's mode to 0700 when
   it reuses a leftover, so every founded mode is 0700 or 0600 whatever the caller's umask.
5. The founded line is `founded authority <hex> in <S>/founded`: stderr before the fork with
   --daemonize, and a log warning, as the fitted-clients warning is.
6. The expiry warning names the certificate path and whole days, `left / 86400`.
7. A start that runs from S/founded's main file (parse found it) syncs S first (`settle`).
8. The test twin gains DETENT_AUTHORITY_STOP_SIGNAL=KILL and DETENT_AUTHORITY_HOLD_AT/_FILE; its
   phases: parsed, founding-stores, founding-read, founding-staging, founding-locked,
   founding-emptied, founding-tls, founding-identity, founding-configuration, founding-renamed,
   founding-synced.
9. The release job in rpm.yml waits for the founding job, as for state-door's.
10. test_state_door_container.sh's last row ("bob's start beside his S") now founds detached
    with `--runtime-dir`, checks the founded line and the main file's owner and mode, then stops it.
11. (Round 2) A start that never held S/.founding's lock leaves it as it is: a planted link or
    file, or a leftover not private to its owner (0777), refuses 78 naming S/.founding until the
    operator removes it. Founding never makes such an entry.
12. (Round 2) A regular S/founded main file that read_table sees after the lookup missed it was
    published by a completing founding: the row runs (main.cc parses again), not a refusal.
13. (Round 2) The F1 test forces the failure with RLIMIT_FSIZE of one byte and SIGXFSZ ignored in
    the twin's child, so the twin needs one hold only; `founding-opened` and `founding-failed` are
    new hook phases, the env names unchanged (the census exclusions stand).
14. (Round 2) F7 and the sync of S get no test: a skipped sync is unobservable without power loss.
15. (Round 2) F6's cleanup made door_unchecked survive the planted check: the lookup's read under
    the lock refuses the planted S too, and now removes S/.founding. The planted start therefore
    also runs with STOP_AT=founding-staging (KILL): a start that writes in the planted S is killed
    there, so the refusal must come from the provisioning call (D152: stronger, not looser).
