# server-composition-adoption: journal

State: ready for review (round 16, D181, F16 and F17 at 10b694a4; CI 46783508987 and Docs 46783508176 at 76e1275a running)
Quest: .campaign/detent/quests/server-composition-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Authority (26a96e4a and before): composed through task::lifecycle, sigterm test, docs. Round 2 (rulings
msg: pin kept as (a); file set widened except service.cc and owner_loop.hh): detent-relay and detent-agent
composed the same way (host.cc and managed_host.cc: StateComponent/ListenerComponent/ReadyComponent,
CoordinatorComponent/ReadyComponent; `task::stop_signals`; `signals.fail` for mirror and coordinator
failures; abandon reported as unfinished, exit EX_TEMPFAIL), D125 for relay and agent
(`detent-relay.json` + `secrets` file; `agent.json` renamed `detent-agent.json`, `managed_path` is its
secrets file), tests for each, docs/mechanisms/server-composition.md complete.

## Next

00000000000000. Round 16 (2026-12-01): D181 jobs: docs be1923 (check, site, links), fails-without d1f9f4 (mutant a142a36d: the previous check with the new cases; 21 SELFTEST misses locally), probe b83c64 (7a4ab0's script). D181 after review r6 (CHANGES at 99f9aeae: F16, F17), code 10b694a4
   (tests/docs/check_docs.py, docs/mechanisms/server-composition.md; main merged first; no C++ changed).
   - One table: `PATTERNS` (8 `Spelling`s: regex, scope, one-line `says`, `cases`, `skipped` as (sentence, why)).
     `claim()` is the list of `says`; the mechanism note holds it between `<!-- spellings -->` markers and every
     run (`note_findings`) refuses a differing, reordered or missing list; the header comment points at the table.
     RULE_CASES is derived from it. The self-test requires each case be refused by its own pattern, and each
     skipped sentence to pass.
   - F16. ls strings with a type letter (`(?=[dl]|-*[rwxsStT])`); `0O`, five-digit and `-perm -0044` modes;
     `go=`, `+t` (symbolic: `[ugoa]*[+=][rwxXst]` or `[ugoa]+[-+=]...`); `\w*chmod\w*` (fchmodat); ACL words
     case-insensitive with `access[\s-]+control`; a paragraph's lines are joined before matching (wrapped
     phrases, and the bare numeral's paragraph scope is implemented: `about` = mode words or a reader file named
     in the paragraph). The bare numeral follows a LEAD word (at, to, be, is, are, as, of, for, use, set, keep,
     make, on, read, write, mode, permission, bits, value) or `.json:`, and is not followed by a unit; other
     wording (and `-w` with no who) is named out of scope in `skipped`. `-perm`, `-pm` and `-m640` are the flag
     pattern.
   - F17. `parse_line`: a listed line must be `[sudo] chmod MODE FILE...` or `[sudo] install -m MODE [-o OWNER]
     [-g GROUP] FILE... DIR/`; any other flag, argument, command, non-octal mode, or missing mode is refused.
     LINE_CASES: +11 lines (`chmod g+r`, `-m640`, `--owner=`, `--mode=`, a trailing flag, `setfacl`...).
   - All 67 refusable r6 probe sentences are cases (the 68th, `-w` alone, is skipped); 21 plain sentences joined
     PLAIN_CASES. Probe 7a4ab0's script on the fix, run locally: 0 MISSED outside `-w`; the one plain refusal is N27's
     "to 200" configuration value.
   - Real tree: the paragraph-wide numeral first hit 20 lines (HTTP codes, "modes-2026", sizes); the LEAD list
     and the unit exclusion bring it to 0 new exceptions.
   - Not done (nits, outside D181): N24, N26 (mode/owner pairing), N27, N28 (stale exceptions), N29.

000000000000. Round 15b: the lead's correction of the symbolic-mode class: `[-+=]` (dash last). The who is optional with `+` and `=` but required with `-`: with `[ugoa]*[-+=][rwx]{1,3}`, `tar -x` and `curl -w` hit 5 real lines (README.md:218, QUICKSTART.md:69, docs/LOGGING.md:46, architecture/dependencies.md:83, quickstart.md:120). Added `+r`, `a+r` refused; `ls -l`, `tar -x` and `curl -w` accepted. Code 99f9aeae; round 15's jobs f9e4fb, 9543ba, c0fb8d ended at 7faa667b and are superseded by the 15b ones.

00000000000. Round 15 (2026-12-01): D180 after review r5 (CHANGES at 1e18f721: F11-F15), code 1d570db7
   (tests/docs/check_docs.py, tests/docs/rule_exceptions.txt, docs/USAGE.md, docs/mechanisms/server-composition.md).
   No C++ changed; the suite set reruns with --build --force because jobs share the build directory.
   - F11, F12. Every scanned line, headings included (`paragraphs()` keeps them), outside the File Permissions
     section and rule_exceptions.txt, is refused when it holds: a leading-zero numeral or `0o` one before any
     punctuation; a bare 3-4 digit one after at/to/be/is/as/of on a line that says mode or permission or names a
     reader's file; a symbolic mode (`[ugoa]+[-+=][rwxXst]*` lists, or `+x`/`=r`); a 9 or 10 character `ls`
     string; `*chmod`, `*facl`, `chacl`; ACL, ACE, access control list or entry. The paragraph scoping of the
     ACL words is gone. The WHO_MAY phrases (was ACCESS) still apply only in a paragraph that names a file (F13).
     RULE_CASES: r4's 34 (F6 and F8) kept exact, r5's 12 + 6, and 13 for the spellings (65); headings
     that end the table's section are HEADING_CASES (refused outside only). A numeral check on listed lines moved
     to line_findings.
   - F14. READS lists each call of `main_file`/`secret_file` in src/ (8) with the table row it belongs to;
     `reader_reads` takes the rule from the call and fails when a call is missing or one is unlisted;
     `table_findings` requires each file's row to carry its reader's rule (and every ruled row a reader). Self-test:
     each READS entry given the other rule must be refused; the probe's moved-`managed.json` table is refused.
   - F15 (1). RULE_LINES entries are (page, line, why); `line_findings` takes each file name's reader entry
     from READS, then the row's modes (must be among the Mode cell's, and not a refused bit) and owner (`-o`
     root or 0 needs "root" in the Owner cell, any other the "service account"); a file with no row, or a line
     with no file, is refused. LINE_CASES holds 7 refused lines. (2): every line of a paragraph, listed or not,
     counts for the names match.
   - Pages: USAGE.md:238 and server-composition.md:125-128 link to the table; 17 other lines (generation readers'
     ACL policy, four counts) are in rule_exceptions.txt with reasons, each an exact line, stale when it leaves.
     The note's check paragraph and the check's header say the check covers only its listed spellings (D180).
   - Probe: .scratch/detent/server-composition-adoption/probe_r5.py is e080d6's script on the new API (its
     harness called rule_findings(page, text, names, rules)): 0 numeral/ACL sentences missed; the 6 F13 phrases and
     the owner sentence it lists are not refused (review matter, D180).
   - Mutant 316059322721: the previous check with the new RULE_CASES; 27 SELFTEST misses locally.

0000000000. Round 14 (2026-12-01): set 849a1d failed one test, test_relay_service A3 ("a relay configuration
   with voters was accepted", `detent-relay --config BAD --status`): since F9 `--status` read only the
   address, CA and name, so it no longer refused an invalid main file. Fix 1b3d2f31: `load_status_target` of the
   relay and the authority runs the one loader in `main_only` mode (`load_host_options(path, true)`,
   `load_service_options(path, true)`): the whole main file parses under D125's shape (unknown fields, voters
   on a relay, limits, heap funding, the `secrets`, key and certificate fields present), and it never opens the
   secrets file, a TLS key or builds a TLS context (the authority's tls lambda skips the key read; the relay
   skips credentials, the private key read and both TLS contexts; the upstream token is empty). test_relay_service
   is unchanged (still `--status`, D152). Check: test_status_unreadable now also runs each daemon's --status on
   a copy of its main file with `misspelled_field` (authority) or `voters` (relay) while the secrets file and key
   are 0000, and requires a refusal; passes locally (0.9 s) at 1b3d2f31. Class: every --status path that loads
   configuration (authority, relay; the agent's --status reads only detent-agent.json, unchanged).
   Mutant a7 8533fed1 (branch mutant/detent/server-composition-adoption-a7, on 1b3d2f31): both
   load_status_target calls load the whole file (main_only false), so test_status_unreadable fails at the 0000
   secrets file. Jobs and F6, F8-F10 mapping in the Evidence table.

0000000000. Round 13 (2026-12-01): D179 after review r4 (CHANGES at cd66ff74: F6, F8, F9, F10). Merged main
   (7629d64e, clean). Code a6c149ee, docs d1a87274.
   - F10 / A8 (class: every file the private reader reads, on each platform). `no_extended_acl` in
     config_trust_internal.hh: Linux refuses a descriptor whose `system.posix_acl_access` attribute exists
     (fgetxattr; ENODATA or EOPNOTSUPP is mode-only); macOS and FreeBSD keep `mode_only_acl` (macOS already
     refused any extended ACL, deny-only included). The reader's open and its after-read recheck both use it.
     Tests: test_private_config.hh refuses three entries per file kind (macOS `everyone allow write`,
     `allow read`, `deny delete`; Linux `u:nobody:rw`, `u:nobody:r`, `u:nobody:---`) and must run them when
     `CI` is set; new test_private_config_reader drives the bare reader (header only), so it runs in a Linux
     container (docker image detent-linux-acl:gcc13, gcc:13 plus acl, a docker volume for ext4 ACLs,
     seccomp unconfined for std::system). Locally: fixed passes; mutant fails at `u:nobody:r` on main.json.
   - F9 / A7 (class: every --status path that loads configuration: authority, relay; the agent's --status
     reads only detent-agent.json). `load_status_target` per daemon reads the main file's address, CA and
     name; it shares the parse with `load_service_options` / `load_host_options`. Test
     tests/detent_relay/test_status_unreadable.py (registered as test_status_unreadable): a running
     single-voter authority with publisher TLS and a relay mirroring it answer --status with their secrets
     file and key at 0000; refuses to run as root.
   - F6, F8 / A6. The File Permissions table in reference/configuration.md is the one place (four columns,
     its rows naming `main_file` or `secret_file` with the bits). check_docs.py: the sentence grammar is
     removed; `table_findings` compares the table with the header's constants; `rule_findings` refuses on
     every scanned page any mode numeral (0NN, 0NNN, after mode/-m/umask, ls strings), `chmod` or `setfacl`
     outside the table, and an ACL or access phrase in a paragraph naming a main, secrets or key file;
     `RULE_LINES` exempts seven exact command lines (the quickstarts' and services' chmod/install), their
     modes checked against their rows. `RULE_CASES` = r4's 29 F6 sentences, F8's sentence and four more;
     each refused outside, accepted inside the section; table mutations refused. Scanned pages now also
     CHANGELOG.md and docs/mechanisms/*.md; `workflow_findings` checks docs.yml runs on each.
   - Pages reworded to link the table: README, QUICKSTART, CHANGELOG, ACTORS, AUTHORITY_ARCHITECTURE,
     AUTHORITY_TRANSPORT, RELAY, SERVICES, SHARED_LIBRARY_DECISIONS (F8's line), USAGE, the note, and the
     site's architecture/relay, durable-authority, durable-relay, managed-delivery, shell-and-agent,
     operations/{authority,security,services}, quickstart, cli/detent-{agent,authority}. Nits: N18 (rc.d
     name), N19 (test_daemon.sh claim), N20 (detent-agent.json row). Not done: N16, N21, N22 (CI rerun).
   - Jobs at 1189b20a: set 849a1d (A2/A4/A5/A7/A8, --build); docs 6f5a26 (A3/A6); Linux reader 8b2290 (A8);
     fails-without: A8 5a426a (Linux, a8), A7 73606e (a7, after 849a1d), A6 ccb58e (pages), 84cd76 (tokens),
     dfb080 (workflow); A1 survey rerun 07daea. The suite gate reads CI's macos-arm64 job (verify queued none).
   - Mutants: a7 1ddefd3c (main.cc x2 from 7629d64e), a8 3eee2562 (the header from 7629d64e), a6-pages
     046c772d (every reworded page from 7629d64e, table kept), a6-tokens eaa9337d (round 4's tokens),
     a6-workflow a706ab4a (docs.yml from 7629d64e).

0000000000. Round 12b: 155f2f failed the three private_config tests with the old code's refusals. Cause: the
   fails-without job 7be2de (mutant e31850b6) builds into the same quest slot checkout (.scratch/ninja) and ran
   between build d02d9a and the suite, so the suite ran the mutant's binaries (its log shows the same three
   messages). No code or expectation changed. 7be2de ran all three tests (one ctest per test; each also lists
   its *_tls_certificates dependency) and each failed: it passes as a fails-without (exit 1). The suite is
   resubmitted with its own `--build` (7680cc), so it rebuilds after the mutant. A5 evidence: 7680cc,
   fails-without 7be2de.

0000000000. Round 12 (2026-12-01): job 702027 failed test_authority_history_large_base and test_authority_voter_hosts
   ("authority TLS key: cannot open private configuration"). Cause: both fixtures named a TLS key file `k` that does
   not exist; since 02ff4903 the authority reads each TLS key through the private-file reader, which refuses a
   missing file. The code is right; 44a346c3 writes a real key file at 0600 beside each fixture's configuration
   (removed afterwards). Sweep: the other authority fixtures (test_private_config, system tests) already write real
   keys at 0600. Jobs at 44a346c3: build d02d9a, set 155f2f (702027 rerun), fails-without 7be2de (26ccfc rerun at
   mutant e31850b6). Docs job 941f91 (fa695597) stands: 44a346c3 touches only two test files. Findings: F5 -> D174
   (quest history-batch-descriptors, not fixed here); F6 -> 09e53f5c (8601f5, fails-without 222d40), rules reduced
   to one per kind at 02ff4903 (docs 941f91); F7 -> 09e53f5c (bb9c01, fails-without bd1b1e), superseded by D175 at
   02ff4903 (test_agent_private_config, fails-without 7be2de).

0000000000. Round 11 (2026-12-01): D175 (A5) and the review's round 3 findings. Merged main (d52daf30; one
   import conflict in test_restart_capacity.py, both sides kept). Code 02ff4903, fa695597 (the TLS fixture writes its
   keys at 0600: LibreSSL, macOS's /usr/bin/openssl, writes -keyout at the umask, 0644 here, which the key rule
   refuses; the quickstart runs the same script; out of the set, recorded under Rulings).
   - Findings: F5 -> D174, its own quest history-batch-descriptors; not fixed here (history.cc, mirror.cc and the
     reserve untouched). F6 -> 09e53f5c (jobs 8601f5, fails-without 222d40), rules reduced to the one rule per kind
     at 02ff4903 (docs job 52a158; the review's check_docs_class.py at 02ff4903 locally: "0 claimed phrasings
     missed"; its M1, authority main at 0644, now passes, as D175 allows). F7 -> 09e53f5c (bb9c01, fails-without
     bd1b1e), superseded by D175 at 02ff4903: detent-agent.json is checked for every field, test
     test_agent_private_config (fails-without 410cbf). The TSan relay_pages rerun: CI 46702316579 attempt 1 failed
     only test_system_relay_pages on linux-tsan (98.84 s, main's known flake, quest relay-pages-tsan-flake);
     attempt 2 green on every job; Docs 46702315661 green.
   - A5 (class: every file a daemon reads by a configured path that is not public). Lifecycle: none (no new state).
     `main_file` (022) and `secret_file` (077) in config_trust_internal.hh are the two masks, the default argument
     is gone, O_NOCTTY added (N17). load_config reads through read_private_configuration(main_file) and keeps
     its 64 KiB bound; ConfigField's `trusted` and the agent schema's flags are gone. Authority main 0027 -> 022.
     TLS keys: the authority's `tls` lambda (peer and publisher) and the relay's `private_key` pass the reader at
     077 before reactor::tls::configure opens them by path (check then open: the TLS library takes a path).
     Certificates and CAs are public. Sweep of readers: authority main/secrets/keys, relay main/secrets/key, agent
     main (load_config, also `detent get`), managed.json; managed.json names only a CA; no other daemon reads a key.
   - Tests (one binary per daemon, shared driver tests/detent_authority/test_private_config.hh): each file kind
     through its loader; refused at every loose mode (main: 0664, 0646, 0666; secrets and keys: 0640, 0620,
     0610, 0604, 0602, 0601), with a second link, as a symlink, with an ACL write grant (chmod +a / setfacl;
     stated as not run where no tool), each refusal naming its file kind, and accepted at 0644 (main) or 0600,
     with the loaded values checked, after each restore. test_authority_private_config (main, secrets, peer key,
     publisher key), test_relay_private_config (main, secrets, key), test_agent_private_config (detent-agent.json
     with only `verbosity`, managed.json). Old expectations flipped: test_reader_capacity (ACL and symlink with
     an untrusted field now refused), test_agent_cli ("cannot open private configuration").
   - Docs: the note's Private files (table: three main rows at 022, three secrets rows and TLS `private_key` at
     077; the packaged account list; the `server_context` deviation now only the expired-certificate refusal and
     `strict`), check_docs.py (Row is file and bits; the link, check and trusted-field rules are gone; "private
     key"/"TLS key" name the 077 rows; PRIVATE_CASES 33), configuration.md, SERVICES.md, USAGE.md, ACTORS.md,
     AUTHORITY_ARCHITECTURE.md, AUTHORITY_TRANSPORT.md, services.md, CHANGELOG.
   - Jobs at fa695597: build 68543c; set 702027 (A2/A4 set plus the three private_config tests,
     test_managed_config); docs 941f91 (52a158 passed at 02ff4903); fails-without 26ccfc at
     mutant/detent/server-composition-adoption-a5 (e31850b6: fa695597's tests, d52daf30's src and include; each of
     the three tests must fail). The 02ff4903 chain (5d8bbe, c1b4d0, 410cbf) was cancelled before it ran.

000000000. Round 10, part (2026-12-01): F6 and F7 of the correctness re-review at 9df98c9f (F5 waits on the
   owner; history.cc, mirror.cc and the reserve untouched). Code 09e53f5c.
   - F6 (class: a page sentence that states a private file's mode, owner, ACL or check otherwise than the
     table's row). tests/docs/check_docs.py now parses docs/mechanisms/server-composition.md's "Private files"
     table (header asserted; a row with no refused bits other than `none` exits) and derives per row: the
     names a page uses (the file cell; `secrets` names both secrets rows; "private file"/"credentials file"
     every 077 row), the refused bits, the trusted-field condition, whether links are counted. A unit (sentence,
     table row, or a whole code block) is refused for: an octal mode, `chmod [ugoa]+rwx` or an access phrase
     (group-readable, readable by the X group, any local user may read, world, group-/world-writable) with a
     refused bit; an ACL grant (setfacl -m, "ACL ... grant"); a root owner (owned by root, root-owned, root:,
     chown root, -o root, sudo install/tee/cp without -o, "root or the service ...") nearest to a mode with no
     group or other read (a code block: root and no service owner for that file); a link check where the row
     counts none; a check of a conditional row's file without its condition. The refusal exemption is per
     clause (parentheses, colon, ", but/and/while"), not per sentence (E1/E2). Colons no longer split sentences
     (G5). PRIVATE_CASES (29: 19 of the review's cases, an ACL grant, F7's 3, 6 that must pass) run on
     every check_docs.py run (SELFTEST lines, exit 1). The old line rule for managed.json/0640 is gone (the
     table covers it). Locally: real tree 0 findings; the review's probe catches 21 of 21 claimed, control and
     outside cases (S1, S3: docs/mechanisms and CHANGELOG stay unscanned); head's rules on 3cb2e0ce's docs flag
     F2's AUTHORITY_ARCHITECTURE:44, RELAY:38, USAGE:161, durable-authority:38.
   - F7 (class: a page claiming a check the code does not make). configuration.md: detent-agent.json has its own
     row ("any; when it sets a trusted field ..., no group or other write") and its own sentence (regular,
     group/other write, owner, ACL, symlink; links not counted); the relay row now pairs 0644/0640 with root and
     0600 with the service account (the new owner rule refused "root ... 0600" there). The note's table row
     no longer claims a link check. Sweep (grep of README, QUICKSTART, CHANGELOG, docs/*.md, the site,
     packaging for detent-agent.json with mode/link/ACL/owner/trust, and every single-link/ACL claim):
     USAGE.md:234 already states the code; SERVICES.md:92 now says the reader fields are trusted, so the
     agent checks that file. No other page. No loader change (owner's, N8).
   - Jobs: build 3518eb; A2/A4 set 7d21f6; docs+site+links 7a0c2a; F6 probe at head 8601f5 (must pass) and
     at 9df98c9f 222d40 (--fails-without); F7 probe at head bb9c01 and at 9df98c9f bd1b1e (--fails-without):
     agent_config_trust.sh's verdicts (two links accepted with and without a trusted field, 0666 refused only
     with one) plus head's check_docs.py on that commit's pages (`--ref FIX`).
   - Results (logs read whole): build 3518eb exit 0; A2/A4 set 7d21f6 86/86; docs 7a0c2a "33 gaps, 33 listed, 0
     unlisted, 0 stale" (no SELFTEST or REMOVED line), 60 pages, 0 broken links; 8601f5 "the real tree: 0
     findings", 21/21 claimed, control and outside cases caught, "0 claimed phrasings missed"; 222d40 failed as it
     must: "11 claimed phrasings missed: G1 G2 G3 G4 W1 W2 W3 R1 R2 R3 R4"; bb9c01: untrusted 0666 two links
     ACCEPTED, trusted 0600 two links ACCEPTED, trusted 0666 REFUSED, page check clean; bd1b1e failed as it must:
     same verdicts, then configuration.md:166 (agent check without its trusted field; relay root 0600) and :172
     (agent link check; agent check without its trusted field). Pushed a8f4f896. Next: `gh run watch -i 120
     46702316579` and 46702315661; if green, ready for re-review of F6, F7.

00000000. Round 9 (2026-12-01), the correctness re-review's CHANGES at 3cb2e0ce (F2, F4 blocking; V5: table,
   class sweep, code). Results (logs read): build b75d8d exit 0; A2/A4 set 7b37b2 86/86 (the 85
   plus test_authority_descriptor_budget); new tests 5d9554 7/7 (descriptor budget, managed config, agent
   secrets mode, authority daemon at 164, relay 78); docs, site and links dbf8a0 exit 0; head verbose 48ccfd:
   "--reactors 1/4/16: max_clients lowered to 164/152/104, every one served; 165/153/105 exits 78; --reactors
   64: not one connection fits under 200; exit 78". Fails-without, each failed as it must: 2bd5b0 (head's
   check_docs.py on 3cb2e0ce's docs: world x3, group read x2, root 0600 x4 lines, all five of F2's lines among
   them); b2b9ae (F4 mutant: "--reactors 16: connection 132 of the 136 max_clients allows was not served:
   ConnectionResetError", after 1 and 4 passed at 136); b19d4f (N11 mutant: test_managed_config "managed
   configuration invariant" at the group-read case, test_agent_secrets_mode "mode 640: refused for another
   reason", the mode passed). Pushed 9df98c9f. Next: `gh run watch -i 120 46677509833` and 46677508536; if
   green, set ready for review.
   - Private files (F2, N11, N12, N13). Table first: docs/mechanisms/server-composition.md "Private files"
     (4371fb71): every file the three daemons read, the mode bits its reader refuses, the call line, and what
     the packaged service account needs. N11 (6a977ef6): one reader for managed.json, at 0077, in
     `load_managed_options` (src/detent_delivery/configuration.cc); the agent's `lstat` check is gone; the
     refusal still says "no group or other access" (test_secrets_mode.sh unchanged). Value test:
     test_managed_config.cc refuses a group-readable managed.json at the library. Class sweep (459725a0): a
     sentence-level scan of README, QUICKSTART, docs/*.md and the site for every config/secrets name beside an
     owner or mode phrase (script .scratch/server-composition/r3/sweep.py, 104 lines read); reworded
     security.md:33, USAGE.md:161, RELAY.md:15,38, AUTHORITY_ARCHITECTURE.md:44, AUTHORITY_TRANSPORT.md:49,
     SERVICES.md:11,72,78, durable-authority.md:38, configuration.md:165,171 (N13: relay and agent main files
     may be root 0644). Packaging units install only directories (no file modes to fix); examples/ names no
     config file. check_docs.py rules (sentence-scoped, N12): world access for a config or secrets file; group
     read (0640/0644/group-readable) for a secrets file; root offered beside 0600 ("root or the service
     account", "service account or root", `install ... -o root`). A sentence stating the refusal passes.
     Each rule fails at 3cb2e0ce's docs: job 261201-071007-2bd5b0 (--fails-without; locally: world 3 lines,
     group read 2, root 0600 5).
   - Descriptor budget (F4, N14). Table first (45dbdcf8), from survey job 261201-064901-4740c4 (macOS, lsof by
     type): single voter 25/34/70/214 at --reactors 1/4/16/64 = 22 fixed + 3 a reactor (KQUEUE 1 + PIPE 2);
     fixed voters +2 a peer (IPv4 in and out), -1 net otherwise (3 voters 27/37/72 at 1/4/16; 5 voters 40-41,
     7 voters 44-45 at 4); relay 22 at its 2 reactors, ready and after load. Code (4b302a82):
     `descriptor_reserve(reactors, peers)` = 32 + 4r + 4p; the authority passes --reactors and its peer count,
     the relay its 2 reactors. Under 200: default shrinks to 164/152/104 at 1/4/16, exits 78 at 64 (reserve
     288). N14: the warning is logged after the fork; stderr before the fork only under --daemonize.
     test_daemon.sh's shrink value is now 164 (was 136 for reserve 64). Class sweep test:
     tests/detent_authority/test_descriptor_budget.py (ulimit -n 200 at 1/4/16/64: default shrinks to K and
     serves K held connections twice plus a transaction on the last, or exits 78; explicit K+1 exits 78, K
     starts; --reactors 16 --max-clients 136 exits 78). Fails-without: mutant
     mutant/detent/server-composition-adoption-f4 (77bc5454, head with 3cb2e0ce's descriptors.hh and mains),
     job 261201-071017-b2b9ae.
   - N11 fails-without: mutant mutant/detent/server-composition-adoption-n11 (7955ca46, head with 3cb2e0ce's
     configuration.cc), job 261201-071026-b19d4f (test_managed_config and test_agent_secrets_mode must fail).
   - N15: configured behavior. `src/detent_authority/main.cc:273` sets `.request_timeout =
     authority_network_timeout` (`ServiceOptions::timeout`, `service.hh:57`, 5000 ms, no file key), and
     http's `request_timeout` is absolute from the wait for a request's first byte, idle time included
     (http:24d2416 `http_asio/response.h:70`; `connection.h:316` takes min(request deadline, now + idle)). So
     an idle keep-alive connection to the authority closes after 5 s, and `--idle-timeout-ms` above 5000 has
     no effect there. Follow-up for the lead (not the two mechanisms here): either start the request clock at
     the first byte (http) or document the 5 s bound.
   - Follow-ups, not done (outside these two mechanisms): N2 (http drains report no unfinished work), N4
     (assert a request straddling the signal finishes), N5 (whole-second timing in test_daemon_sigterm.sh),
     N6 (one private_authority helper), N10 (agent --shutdown-timeout-ms exits 1, not EX_USAGE), N15 above.

0000000. F3 fast-fail (2791316c): test_daemon.sh waits at most 10 s for the unfittable --max-clients to exit and
   then names "expected exit 78 (EX_CONFIG)" and what happened (still running, or the wrong code); the shrink
   case waits 10 s for the 'max_clients lowered to 136' warning and names it; test_relay_sigterm.py has the same
   bounded wait (10 s, was 30). The checks are unchanged (D152). Mutant ref
   mutant/detent/server-composition-adoption-f3b (aa8b734c = head plus dd2693e3's no-raise change). Confirming
   jobs at 2791316c, read each log when done: F1 (test_authority_service, fails-without 410763) = the A2/A4 set
   261201-061143-36da36; F2 (docs check, fails-without 797a84) = 261201-061146-d9d0f1; F3 = 261201-061141-12c332
   (passes at head) and 261201-061149-403c6c (must fail with the new message). Then push.
   Results (logs read): build a9ceb8, F3 case 12c332 (authority daemon and relay sigterm pass), A2/A4 set
   36da36 (85/85), docs d9d0f1 all exit 0 at 2791316c. Mutant 403c6c failed as it must with the new message:
   "an unfittable --max-clients was not refused within 10 s: expected exit 78 (EX_CONFIG), the daemon is still
   running" (relay: the same, "the relay is still running"), in 12 s, not ctest's 90 s. Confirmation per
   finding at the head: F1 = 36da36 (includes test_authority_service; fails-without 410763); F2 = d9d0f1 (docs
   check; fails-without 797a84); F3 = 12c332 (fails-without 403c6c, replacing e73b08).

000000. Round 6 (2026-12-01). The lead widened the set; A4's authority half is written (c5fe6e28 code and tests,
   eb13be12 docs): `detent-authority.json` holds process and role settings, `secrets` names the private file with
   the credentials (service_options.cc, the patch applied to the split loader), `--authority` gone, main.cc
   reads the one file through `load_config(..., role_fields)` and `load_service_options(file.path)`. Every test
   that starts an authority writes the pair and passes `--config`. New checks: test_service.cc (secrets mode 0640/
   0604/0660/0666 refused, missing refused, credential in the main file refused) and test_daemon.sh (the daemon
   exits nonzero naming the group-readable secrets). Next: read the four jobs; fix what fails; paste the
   Evidence table; set ready for review. Out-of-set edits recorded under Rulings.

00000. Round 5 (2026-12-01). Committed the leftover doc renames (04b4c6d4), merged main (a7777950, clean, 391
   commits). Queued the Ninja build at the merge, then the three evidence jobs `--after` it. The authority
   half of A4: service.cc is released, but the loader now lives in src/detent_authority/service_options.cc
   (split by relay-mirror-idle-wake) and neither it nor tests/detent_authority/*, tests/detent_system/authority.py,
   packaging/*authority*, bench/idle-wakeups/seal_window.py is in my file set (brief shows main.cc only), so
   I stop there and ask the lead to widen the set (Blocked on). Next: read the jobs; if green push for CI.

0000. 6d2c22 failed only test_system_managed_relay: evidence.py refused 11454 untracked files under website/ in the
   job slot (left by an earlier docs job; main renamed website/ to site/, whose .gitignore covers them). Not
   code: removed the stale slot directory and resubmitted at the head (284c58, 04c733, 6a11a1). All other
   19 tests in 6d2c22 passed, including both SIGTERM tests, dual_stack, relay_service.

000. Round 4 (2026-11-25). 8c5054 (relay, agent, authority daemon tests at 6fc9eb14) passed. CI at ddc4f263
   was green on every platform but pin-check, so 25458690's failures are fixed (ddc4f263, c218fe2b). pin-wave
   landed: merged main (99111d8b), took main's cmake/dependencies.json (task pin gone from this branch). Main
   moved website/ to site/, replaced http's setters with http::Limits and http::Tls (the three services now
   build one Limits: max_clients, max_in_flight, idle, request, shutdown_grace, max_body), removed
   defaults.json and `detent get`'s capacity flags: took main's text everywhere, renamed agent.json and
   relay.json in it. Authority half of A4 (`--authority` to `--config`) stays out: service.cc is split and held
   by relay-mirror-idle-wake (review), and multi-voter-idle-wake waits behind it. Next: read 6d2c22, then one
   job per criterion at the final head, push for CI, set ready for review.

00. Round 3. CI at 25458690: macos x2, linux x86_64 clang and gcc, tsan passed (relay SIGTERM fixed). Failed:
   pin-check (task pin, pin-wave's); test_authority_daemon_sigterm on linux asan and arm64-gcc ("1
   responses were cut short": curl 52, an unread request declined by the stop, the relay's cause);
   test_system_relay_pages on asan only ("did not send the delta as pages", relay deltas 0, delta_records
   1 after a 5 s paused rewrite; passed at 820f6a91 and on every other platform, no failure on main).
   ddc4f263 merged main and made the authority test count only curl 18 as torn, and require every
   request before the signal to complete (per-client line counts). 3c4e62 runs it x20; 5a97da runs relay_pages
   x3 locally (Release). Next: read both and the CI at ddc4f263; if relay_pages fails again on asan, run it
   at main's commit in CI terms before touching the relay. The old authority script did not reproduce
   locally (CI only: slow runners), so no --fails-without job for it.
0. Read the jobs in State. 9a4c8d and CI (every platform) failed only test_system_relay_sigterm. Cause: the
   test's classification, not the relay. An instrumented copy of the test on the 820f6a91 binaries found
   every "torn" outcome (14 over 8 runs) was a clean EOF after 0 response bytes, on connections opened at
   most 125 ms before SIGTERM: the stop ends the TLS handshake and the read of a request not yet read
   (Kronuz/http: the session token reaches only those waits), so no request was admitted. None was a
   partial response. c218fe2b counts only a begun-and-unfinished response as torn, fails on any
   unanswered close before the signal, and reports requests sent before and answered after it; 10 of 10
   local runs passed. d3d9f7 runs the old test at the head (passes when it fails).
1. Links: 4ad9fdbf fixed both listed exceptions (splash home's #_top, durable-relay's relative .md link).
2. CI macos-x86_64 also failed test_local_disk_store (line 191, lease collection) at 820f6a91; detent_local
   is untouched here and it passed on macos-arm64. If it recurs, show it at main.
3. After pin-wave and multi-voter-idle-wake land: merge main, drop the task pin line, apply
   `.scratch/server-composition/d125-authority-service.patch` (service.cc loader: process fields skipped,
   `secrets` file for the credentials; unverified, not compiled) and finish the authority half of D125
   (main.cc `--authority` gone, every test that starts an authority passes `--config`).

## Blocked on

Nothing. Settled: the main files' rule (D175, below kept for the record).

- Lead's ruling (round 9, settled by D175 = option (a) plus 077 for TLS keys): the main files' rules differed. `detent-authority.json`
  refuses group write and any other access (027, `service_options.cc:58`); `detent-relay.json` only group or
  other write (022, `relay/configuration.cc:139`); `detent-agent.json` is read only by `load_config`, which
  checks owner, mode (022), symlink and ACL only when the file sets a trusted field. The table and every page
  state the rules as they are. Options: (a) one rule, 022 through `read_private_configuration`, for every
  main file (the authority's no longer holds a secret; the agent's gains the owner, link and ACL checks for
  every field); (b) 027 for all three; (c) keep as is. Recommend (a): one rule per kind of file, main 022 and
  secrets 077. msg-517 to the lead names it, with the files outside the set this round edits.

- msg (pin-wave ordering): the task bump cannot be reverted. main's pin task:bdafa5f predates
  task::lifecycle (task:919d232) and has neither lifecycle.hh nor process.hh; f937bc2 has both. The
  branch is built on them: `task::lifecycle` in the three mains/hosts (src/detent_authority/main.cc,
  src/detent_relay/host.cc, src/detent_agent/managed_host.cc) and process.hh's run_daemon/ProcessLock
  behind detent_cli. At main's pin it does not compile. Options: (a) pin-wave takes the task bump and
  this quest lands after it, with cmake/dependencies.json handed to pin-wave now (this branch drops
  its line once pin-wave lands); (b) this quest lands first carrying the bump and pin-wave rebases on
  it. Recommend (a), minus the hold: release cmake/dependencies.json to pin-wave, which pins task at
  or after f937bc2. tools/w5/first_read.py is only the agent.json to detent-agent.json rename (2
  lines): kept.

Nothing new; the lead's rulings stand. Still true:
- pin-check is red until pin-wave (the one-line task pin is the branch's, per ruling 1).
- The authority half of D125 waits on service.cc (multi-voter-idle-wake holds it); with it, `--authority`
  is replaced by `--config` in every test that starts an authority (authority.py, tests/detent_authority/*,
  bench) and `authority.json` fixtures split their credentials into a secrets file.
- Widen the file set (none reverted; each follows from D125's file names, the hosts' signatures, the
  A2/A4 tests, or the link fixes): `QUICKSTART.md`, `README.md`, `bench/idle-wakeups/pair.py`,
  `cmake/dependencies.json` (task pin, ruling 1), `docs/{ACTORS,LOGGING,READER_CAPACITY_ARCHITECTURE,RELAY,SERVICES,USAGE}.md`,
  `packaging/**`, `src/detent_agent/managed_host.hh`, `src/detent_relay/host.hh`,
  `tests/detent_agent/{test_agent_cli.cmake,test_reader_capacity.cc,test_secrets_mode.sh}`,
  `tests/detent_authority/test_daemon_sigterm.sh`, `tests/detent_delivery/test_managed_process.sh`,
  `tests/detent_relay/{test_relay_config.cc,test_relay_service.py}`,
  `tests/detent_system/{first_read_gate,managed,run_agent_sigterm,run_trust_negatives,test_dual_stack,test_relay_sigterm}.py`,
  `tests/detent_system/test_agent_sigterm.sh`, `tools/w5/first_read.py`,
  `website/src/content/docs/{architecture,guides,operations}/*`, `website/src/components/PageTitle.astro`,
  `tests/docs/link_exceptions.txt`.
- Earlier list, for the record: `src/detent_relay/host.hh`,
  `src/detent_agent/managed_host.hh` (their `run_host`/`run_managed` signatures), `src/detent_cli/config.*`
  (in set), `tests/detent_relay/test_relay_config.cc` and `test_relay_service.py`,
  `tests/detent_system/{managed,test_dual_stack,first_read_gate,run_trust_negatives}.py`, the new tests,
  `tests/detent_delivery/test_managed_process.sh`, `tests/detent_agent/{test_agent_cli.cmake,test_reader_capacity.cc}`,
  `tools/w5/first_read.py`, `bench/idle-wakeups/pair.py` (relay and agent file names and the relay's
  split), `packaging/**` (config file names), `README.md`, `QUICKSTART.md`, `docs/{RELAY,USAGE,ACTORS,SERVICES,LOGGING,READER_CAPACITY_ARCHITECTURE}.md`,
  `docs/diagrams/actors-where.d2`, `website/src/content/docs/{operations,architecture,guides}/*` (file
  names and the relay's capacity key). Historical docs (`docs/measurements`, `docs/status`, `docs/reviews`,
  `docs/dev`) still say `agent.json`/`relay.json`.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | docs/mechanisms/server-composition.md (the three mains' tables, deviations with owners, Descriptor budget, Private files, tests); survey 261201-064901-4740c4 |
| A2 | 261201-091801-7d21f6, 261201-070957-7b37b2, 261201-071000-5d9554, 261201-071613-48ccfd; fails without: 261122-210411-d3d9f7, 261201-071017-b2b9ae |
| A5 | build 261201-132342-d02d9a; set 261201-133359-7680cc (90 of 90 passed at 11b3078d, rebuilt in its slot); docs 261201-125601-941f91; CI 46748421723 (queued at 11b3078d); fails without: 261201-132346-7be2de (all three tests failed at e31850b6) |
| A3 | 261201-091747-3518eb, 261201-091804-7a0c2a; fails without: 261201-053056-797a84, 261201-071007-2bd5b0; CI 46677509833 at 9df98c9f green; CI 46702316579, Docs 46702315661 at a8f4f896 (pending) |
| A4 | 261201-091801-7d21f6, 261201-071000-5d9554, 261201-091807-8601f5, 261201-091813-bb9c01; fails without: 261201-053043-410763, 261201-061149-403c6c, 261201-071026-b19d4f, 261201-091810-222d40, 261201-091817-bd1b1e |
| A6 | docs 261201-162651-a5e837 (round 15b, D180), CI 46778904821, Docs 46778904268 at 99f9aeae; probe 261201-162639-65a5eb (e080d6's sentences on the new API); fails without: 261201-162655-1bb28b (mutant 7db4114e3e18: the previous check with the new RULE_CASES), 261201-144815-ccb58e, 261201-144819-84cd76, 261201-144823-dfb080 (F6 and F8) |
| A7 | set 261201-162435-393a01 (round 15, rebuilt with --build --force), 261201-152147-729ade (includes test_status_unreadable and test_relay_service A3, rebuilt with --build --force); fails without: 261201-152154-6ffd83 (mutant 8533fed1, after the set); F9 -> a6c149ee and 1b3d2f31 |
| A8 | Linux reader 261201-152218-0a3dfa (rerun of 8b2290); set 729ade (macOS entries); fails without: 261201-144808-5a426a; F10 -> a6c149ee, d1a87274 |
| F16-F17 (D181) | docs 261201-165902-be1923 (check_docs self-test, site 60 pages, 0 broken links) at 7e5cb883; probe 261201-165909-b83c64 (7a4ab0's script at the fix: 0 MISSED except the named out-of-scope `-w`; its 2 BAD F15 lines are N26's mode/owner pairing, as at 99f9aeae); fails without 261201-165905-d1f9f4 (mutant a142a36d, 21 SELFTEST misses); CI 46783508987, Docs 46783508176 |
| F-map | F11 -> 1d570db7 (docs 261201-162651-a5e837; probe 65a5eb; fails without 261201-162655-1bb28b); F12 -> 1d570db7 (same jobs; USAGE.md:238 and server-composition.md:125-128 reworded); F14 -> 1d570db7 (READS, self-test 'a reader that gives X the other rule', same docs job); F15 -> 1d570db7 (line_findings, LINE_CASES, paragraph names over every line); F13 -> the check's header and the note say what it covers; F6 -> d1a87274 (docs 93ed1e; ccb58e, 84cd76); F8 -> d1a87274 (dfb080); F9 -> a6c149ee, 1b3d2f31 (729ade, 6ffd83); F10 -> a6c149ee (0a3dfa, 5a426a); F4 survey 261201-152218-12c384 (rerun of 07daea) |

Confirm: F16=261201-165902-be1923 F17=261201-165902-be1923 (the docs job runs the self-test: PATTERNS cases, LINE_CASES, the note's list; fails-without 261201-165905-d1f9f4; probe 261201-165909-b83c64) F11=261201-162651-a5e837 F12=261201-162651-a5e837 (the docs job runs the self-test with the F11 and F12 sentences; F14 and F15 have no confirm lines).

Note (lead): 261201-043027-1e256c and its rerun 261201-045800-72e871 passed 85 of 86; the one failure each time was test_authority_restart_wake (round 1 stopped in 203 ms; round 3 in 262 ms, bound 200 ms), main's known flake that authority-restart-wake fixes. 71a687 runs the same set without it; CI ran it green.

## Result

Detent's three daemons are composed through task::lifecycle (authority main.cc; relay host.cc; agent
managed_host.cc), with task's process.hh behind detent_cli (daemon.cc gone). The branch is 39 files
(+1370 -491) over main in src, docs and tests. Docs: docs/mechanisms/server-composition.md (the mains'
tables, deviations with owners, tests), plus RELAY, USAGE, SERVICES, LOGGING, ACTORS, the website pages and packaging.
SIGTERM under load: authority x20 at ddc4f263 (3c4e62, exit 0), relay x20 (68087b), agent in 8be4f9; CI
45191385043 at ddc4f263 green on every platform and sanitizer except pin-check. D125 for relay and
agent: detent-relay.json/detent-agent.json plus a private secrets file (group/other access refused).
The authority half of A4 (`--authority` to `--config`, credentials to a secrets file) is in c5fe6e28.


## Rulings I made

- Round 16: the bare numeral is refused only after LEAD words in a mode or reader-file paragraph, not anywhere in it:
  anywhere hit 20 real lines (HTTP codes, sizes, a "modes-2026" path); the sentences beyond LEAD are in `skipped`.
- Round 16: `spelling(line, named)` stays as a one-line helper (r6's probe calls it).
- Round 13: the Linux ACL presence check is the private reader's only (`no_extended_acl`); `mode_only_acl`
  and the generation readers' `DenialsAllowed` keep their Linux mask policy (detent_local, not this quest;
  a fgetxattr per open on the reader path).
- Round 13: the closed check refuses numerals, `chmod` and `setfacl` on every scanned page, but an ACL or
  access phrase only in a paragraph that names a main, secrets or key file: other notes (change-file,
  reader-core, the cpp-api pages) state the generation files' ACL policy, which is not this table's.
- Round 13: the quickstarts and services page must run `chmod`/`install -m` as written (e2e), so
  RULE_LINES lists those seven lines exactly, each checked against its rows.
- Round 13, outside the set (each a one-line consequence of D179): .github/workflows/docs.yml (lead named
  it), include/detent_relay/configuration.hh and src/detent_authority/service.hh (the StatusTarget
  declarations), docs/CONSOLIDATION_RESPONSE.md and docs/DISTRIBUTION_ARCHITECTURE.md (mode numerals),
  tests/docs/docs_exceptions.txt (the stale `private_key` line; the table now names it).
- Round 12b: a mutant fails-without job shares the quest slot's build tree; a suite job that follows it carries its own --build.
- Round 12: the two failing fixtures are fixed, the rule untouched (D152, D175): they named a nonexistent key `k`.
- Round 11: TLS keys are checked by the one reader and then opened by path by reactor::tls (it takes a path, not
  bytes); the check-then-open window is the operator's directory, as for any configured path.
- Round 11: load_config keeps its 64 KiB bound after the one reader's 1 MiB (the listed deviation stays).
- Round 11: the A5 tests do not run the owner check (it needs another account); the refusal of another owner is
  the same expression as before and is stated in the header.
- Round 11, outside the set: tests/detent_authority/tls_certificates.cmake sets each generated key to 0600 (three
  lines), a direct consequence of D175's key rule.
- Round 11: docs/SHARED_LIBRARY_DECISIONS.md:90 ("Detent ... has no equivalent TLS-key trust check") is a dated
  decision record outside the set; the lead may update it.

- Round 10: PRIVATE_CASES live in check_docs.py and run on every check, so CI's existing docs job runs them;
  a separate test file would need tests/docs wiring and docs.yml outside the set.
- Round 10: configuration.md describes the trusted fields in words, not by key: naming `publisher_user` and
  `reader_validation` on a config page makes their docs_exceptions.txt lines stale (outside the set). The
  lead may name them and drop those two lines.
- Round 10: the table (docs/mechanisms/server-composition.md) is read from the checker's own checkout, not
  DETENT_DOCS_ROOT, so the rules are the checker's own when it checks another tree.

- Round 9: reserve terms are the measured count plus a margin: fixed 22 -> 32 (journal rotation, checkpoints,
  history fetches are transient), reactor 3 -> 4, peer 2 -> 4. Linux is not measured locally; its loop is the
  same 3 (asio epoll reactor: epoll, eventfd, timerfd), and CI runs test_descriptor_budget.py on Linux.
- Round 9: a default that cannot fit one connection exits 78 (it already did when the limit was below the
  reserve); test_descriptor_budget.py asserts it at --reactors 64.
- Round 9: check_docs.py keeps its line-scoped managed.json/0640 rule (D152) and adds the sentence rules.
- Round 9, files outside the set (msg-517 named them before the edits): site/src/content/docs/operations/security.md,
  src/detent_delivery/configuration.cc, tests/detent_delivery/test_managed_config.cc, the new
  tests/detent_authority/test_descriptor_budget.py.

- The relay SIGTERM failure was the test's: a connection closed before any response byte after the signal
  is the stop refusing an unread request (Kronuz/http's contract), not a cut response. Kept the http
  contract; a Go-style wait for a fresh connection's first request would be a Kronuz/http change. Noted:
  closing with pipelined requests unread sends RST, which can drop a written reply (lingering close),
  also Kronuz/http's.
- Merge conflict in test_managed_process.sh: took main's wait_until helpers, renamed agent.json to
  detent-agent.json in them.

- Authority exit codes: a bad option value exits EX_USAGE (note step 1); other errors still exit 1.
- Defaults max_clients 1024, max_in_flight 1024, idle_timeout_ms 75000 (the note's Settled 5): the authority gains a 75 s idle close it did not have.
- The listening line is logged when http starts, not at ready, because the existing daemon tests read the port from it while the parent still waits.
- 26a96e4a: detent_cli links task::asio and drops its empty daemon.cc (cause of the CI Build failures); documented the new flags on the website reference pages.
- The authority's half of A4 (`--authority` to `--config`) stays out: it needs service.cc's loader (not mine) and edits tests/detent_authority/* and authority.py outside the file set; the patch under .scratch has it.
- Kept the 5 ms leader wait as a `sleep_for` inside `LeaderComponent::start`, recorded as a deviation ending with loop-idle-waits.

- Round 6, outside the widened set, each a direct consequence of the loader change and one line to a few: tests/detent_authority/test_service.cc, test_voter_hosts.cc and test_history_large_base.cc (they call load_service_options with inline credentials; they now write the secrets file), tests/detent_system/test_mixed.py (reads the credentials from authority-0-secrets.json), packaging/homebrew/detent.rb (a caveat naming `--authority`). The packaging launchd, rc.d and systemd files already passed `--config detent-authority.json` and are unchanged.
- The secrets file must be mode 0600 (no group access), as the relay's; the main file keeps the old rule (0640 allowed). A credential left in the main file is refused as an unknown field.
- `--status` loads the role file when one is found (so it probes the configured publisher TLS); without a file it probes loopback as before. Starting without a file exits EX_USAGE.
- CHANGELOG.md is not in the set; it needs an entry for the authority's file change (lead).

- Round 7: "authority did not elect an available leader" (test_system_relay_pages, test_system_agent_sigterm) was the tests', not the loader's. `widen()` in run_relay_pages.py (also used by run_agent_sigterm.py) globbed `authority-*.json`, which also matches `authority-N-secrets.json`, and wrote `application_limits` into it; the secrets file allows only `credentials`, so all three voters exited 1 ("unknown or duplicate field", events.jsonl of the kept dirs) and the fixture waited 15 s. Fix 021daf98: `voter_files()` in authority.py names the three main files; run_relay_pages.py and test_restart_capacity.py (same glob, not in CMake, outside the set, one line) use it; `Authority.leader()` raises "every authority member exited, codes [...]" at once. Class swept: every `authority-*.json` glob and every reader of `authority-N.json`/credentials in tests, tools, bench (network.py reads only the main file's voters; test_mixed reads the secrets file; the rest write both). The failing relay_pages and agent_sigterm at c5fe6e28 are the fails-without.
- test_authority_restart_wake (a7c9b1, stop 258 ms round 0): known flake on main, quest authority-restart-wake; not mine.
- Round 7b: CI 46632590200 at dd546309 failed test_relay_seal_missing and test_support_ports on every platform; my -R missed both. (1) tests/detent_relay/test_relay_seal_missing.py (outside the set, one line) rewrote `relay.json` in the pair fixture's directory; the fixture writes `detent-relay.json` since the rename: now named so. Other users of Pair read no config by name. (2) tests/detent_system/test_relay_sigterm.py (in the set) reserved ports by binding port 0 and closing (test_support_ports forbids it); now `lease_ports`. Class: every old config file name and every port-0 bind in tests/bench/tools: grepped, no other. Fixed at 60b0ec20; the -R now includes `^test_relay_`, `test_support_ports`. CI run 46646853847 at 96e113f9.

- Round 8, review CHANGES (correctness, 11558136). F1 d04fa344: `read_private_configuration(path, forbidden)` (include/detent/config_trust_internal.hh, outside the set, one parameter and the open check) is the one reader; the relay's `read_file` and the authority's main and secrets files call it (nlink, ACL, size now checked for the authority's main file too). Errors read "authority secrets: private configuration ownership, permissions or size" / "cannot open private configuration"; test_service.cc and test_daemon.sh updated. Test: test_service.cc grants `chmod +a` (macOS) or `setfacl` and requires the refusal; fails-without = mutant 0813da34 (mode_only_acl accepts everything) in 261201-053043-410763. Class: every reader of a daemon's config or secrets file: relay config and secrets (shared reader now), agent managed.json (`load_managed_options` already uses the shared reader plus `require_private_secrets` 0077), authority main and secrets (now shared), `load_config` (detent_cli, the process settings, checks its own trust, ACL included at config.cc:157).
- F2 9701a7dc: managed.json, the secrets files: service account, 0600; main files root 0640 with the service group (or the service account 0600); services.md installs each with `-o/-g`; AUTHORITY_TRANSPORT.md `--config`; grep over README, QUICKSTART, docs/*.md and the site for `--authority`, `0640`, `install -m`, `managed.json` modes: no other hit (docs/status, dev, reviews, measurements are history). tests/docs/check_docs.py (outside the set) fails on the removed flag and a managed.json 0640 mode; fails-without = mutant 604cfeba (job 261201-053056-797a84).
- F3 b3ef23d2: `detent_cli::fit_clients` (src/detent_cli/descriptors.hh) calls `reactor::raise_open_files(max_clients + 64)` in the authority's and the relay's mains before the fork; explicit value the limit cannot hold exits EX_CONFIG (78), the default shrinks with a stderr warning; src/CMakeLists.txt gives detent-relay `reactor::tls` for the include. Tests: test_daemon.sh (`ulimit -n 100` with `--max-clients 1024` exits 78; `ulimit -n 200` default lowers to 136) and test_relay_sigterm.py (relay exits 78); fails-without = mutant dd2693e3 (job 261201-053059-e73b08). `server_context` not adopted, listed as a deviation: it adds a refusal of keys readable by group/others and expired certificates plus `strict`, a deployed-behavior change for the owner. The stale rows (setters, no descriptor check), the Status line and the outcome item are corrected. The relay's `--max-clients` and the role file's `max_clients` are the same key, so the flag-or-file value is "explicit".
- Nits done (b3ef23d2): N1 (usage text and docs per daemon: relay and agent hurry, authority nothing), N3 (the authority reference row for `--shutdown-timeout-ms`), N7 (listed as a deviation row), N9 (usage text). Follow-ups, not done: N2 (http drains report unfinished work: off-loop stop_accepting/wait_requests), N4 (assert a request in flight at the signal finishes; risks flaking under load), N5 (test_daemon_sigterm.sh times the bound in whole seconds), N6 (one `private_authority` helper for four tests, test_relay_sigterm.py and pair.py), N8 (the agent's role/process split: lead's ruling; listed as a deviation row), N10 (agent `--shutdown-timeout-ms` exits 1 not EX_USAGE: the agent's main has no usage-error type).
- Files outside the set I edited: include/detent/config_trust_internal.hh, tests/docs/check_docs.py (new `removed()` check), tests/detent_relay/test_relay_seal_missing.py (round 7b); new src/detent_cli/descriptors.hh is in src/detent_cli/**.
- CI runs 46657229077 and 46657228128 at 995ac970 (code at b3ef23d2). Docs rerun: 261201-053118-832bfa (A3).
