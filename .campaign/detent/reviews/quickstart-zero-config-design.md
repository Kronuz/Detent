# quickstart-zero-config review: design

Commit: 6b3037085c78f78ee14b0536c26a32506a5c3b13
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This round re-reviews the whole founding mechanism in revision 5. The design and model are at
6b303708; the branch head ee9efd05 changes only the journal. It follows a third round on one
mechanism: founding never touches an operator's or another role's files. Revision 5 applies three
rulings by the lead:

1. Refuse rather than overwrite (round 2).
2. Publish with one rename of a staging directory onto an absent or empty target, with no resume
   (round 3).
3. Found in `S/founded` and never write `C` (round 4's service-owned `/etc/detent` was refused).

I reviewed the lifecycle as a whole: every path it writes, every state and event, and every reader
of what it writes. I read `git diff fd398ad2..6b303708`, the design and model whole, and the code
each cites.

**The write protocol holds.** No path writes, renames or removes a name that another role or an
operator owns. That covers `C`, `S`, consensus's and completion's internals, and every service
manager (table 1). B7 and B8 close by construction: consensus's `.new` names exist only inside
founding's own staging directory, and nothing resumes. N17 has its C3 check, and N18 is closed.

**Two blocking findings remain, with one root.** `S` is `0700` and the account's. Rounds 4 and 5
moved D3's gate and the lookup's new candidate inside it, and the design reasons only about callers
that own `S`.

1. B9: under `--system`, `detent get NAME --system` is the documented system read. Once C7 drops
   the RPM's public `detent-agent.json`, every local user except the account and root loses it.
   D3's gate is a file in `/var/lib/detent`, which those users cannot search.
2. B10: `--status` reads the lookup's new candidate, though D1 says only invocations release 1
   refuses read it. The design does not say what a caller reads there when it cannot search or
   locate `S`, and release 1's idiom throws in that case.

B9's invariant is B5's (D3 is additive) and B10's is N10's (founding only where release 1
refuses), so each opens a converge item. Both came in with round 4's `0700` founded directory, and
round 5 kept them. N19 to N24 are non-blocking.

## Evidence I relied on

- Model job 261221-201217-aa137e, at 6b303708: still queued when this was written. The journal's
  local run of the same file gives 28,864 runs with 0 failures, hosts 27/27, operator states
  38,266/38,266, and every ablation failing.
- Round 1's probe 261221-174422-69d1d2 (cases A-E: release 1's read-started agent). No code has
  changed since, so its results hold, and D3 and C5 still cite it.
- The earlier model jobs (261221-182509-903e66, 261221-190421-f4bed3, 261221-195911-c3678d) and
  probe 261221-192722-604cd9 tested designs that revisions 4 and 5 replaced, so they are superseded.

## What I checked myself

The scripts are in `.scratch/detent/review-quickstart-zero-config-design-r4/`; rerun them on a fix.

1. **Probe 261221-202950-ca0465** (`unsearchable_state.sh`, `exists_probe.cc`): still queued. It
   builds `S/founded/{managed.json,detent-authority.json}` and clears `S`'s mode bits. A non-root
   owner of a mode-`0000` directory is then denied search, as every other user is on a `0700`
   directory. The probe then reads D3's gate and the lookup's candidate with release 1's idiom
   (`std::filesystem::exists`, `config.cc:101,128`), with `exists(p, ec)` and with
   `symlink_status(p, ec)`, and with a control at `0700` as the owner.
2. **Probe 261221-202952-462907** (`model_reasons.py`): still queued. It loads the model from the
   job's checkout and runs the model's own scenarios for each ablation. It tallies every failure by
   scenario and normalized reason (the model prints two examples per kind), and prints the reason
   the design claims beside them.

I read these, at 6b303708 unless another commit is named:

- `git diff fd398ad2..6b303708` whole; the design and the model whole; the journal at ee9efd05.
- `src/detent_cli/config.cc:1-182`; `src/detent_authority/main.cc:55-133,316-360,455-478`.
- `src/detent_agent/main.cc:25-96,160-200,250-282,297-340,415-433`;
  `src/detent_agent/config.cc:13-67`.
- `src/detent_authority/service_options.cc:48-81,240-252,315-345`;
  `src/detent_authority/service_runtime.cc:256-292,919-990`;
  `include/detent/config_trust_internal.hh:138-176`.
- `src/detent_delivery/configuration.cc:48-60,115-150`; `src/detent_local/directory.cc:60-138`;
  `src/detent_local/disk_store.cc:482-494`; `src/detent_agent/managed_host.cc:228-240`.
- `src/CMakeLists.txt:100-125`; `src/detent_authority/CMakeLists.txt`;
  `tests/detent_authority/CMakeLists.txt`; `cmake/dependencies.json:188-193`.
- Every packaging file: the three systemd units, the four plists, the three rc.d scripts, the RPM's
  `cpack.cmake`, `config/*` and scriptlets, and the formula.
- File Permissions (`site/src/content/docs/reference/configuration.md:161-188`), `services.md`,
  `shell-and-agent.md:105-127` and `docs/SERVICES.md:25-55`.
- The release 1 fixtures: `cli/*.exits`, `operator/detent-get.txt`, `compat/operator.sh:128-150`,
  `compat/cli_flags.sh:34-35` and `compat/config_dump.cc:1-120`.
- In other repositories:
  - consensus `admission_join.h:385-460,660-806` at 514f0086;
  - completion `posix.h:60-115,410-460` at 9289796;
  - reactor `reactor_tls.h:310-322,340-390` at f3775667;
  - Xapiand `identity.h:50-65,118-130` and `identity.cc:225-280,350-395` at 0bb3ca326.

### 1. Every path founding writes, against who else writes there (risk 1)

| Where | Founding creates, renames or removes | Who else writes there | Overlap |
|---|---|---|---|
| `C`, every platform and mode | Nothing. In macOS user mode `S` is `C/state`, so `C` and `C/state` are created when absent, as release 1's agent already creates them (`directory.cc:73-129`) | The operator's main, managed, secrets and TLS files; the RPM's `detent-agent.json` and samples (`cpack.cmake:24-25,52-55`) | None (N23 is about the preamble's wording) |
| `S` | `S` and its missing ancestors (user mode); `S/.founding`; `S/founded`, as a rename target only when it is absent or an empty directory | `S/authority` and `S/authority.history` (`service_runtime.cc:923-929`); `S/agent` (`config.cc:78-80`); `S/producer` (C4) | None. `.founding` and `founded` are founding's alone, and a non-empty `S/founded` is refused |
| `S/.founding` and `S/.founding/tls` | The eight files and their `.new` names: consensus's `stage` removes, creates and writes (`admission_join.h:405-425`); `publish` renames, and its failure path removes the staged names (`:431-456`). Also a leftover's entries | Nobody | None |
| Completion's and consensus's internals | No lock file: `lock_owner` in directory mode flocks the directory's descriptor only (`posix.h:430-445`). Opening a `PosixIO` creates nothing, and refuses a link, a foreign owner, and a group- or other-writable directory (`posix.h:94-113`) | | None |
| systemd, launchd, rc.d, brew services | Nothing at run time; C7 edits the templates | The packages | None |

The protocol's one gap is the principal: a root start under `--system` writes these names as root,
inside the account's `S` (N21).

### 2. Every state and event of the lifecycle

| State at a start | Event | Revision 5 | Holds |
|---|---|---|---|
| A main file in `C` (user, else system) | Start | Runs from it, as release 1 | Yes |
| `--config` names an absent file | Start | Refused, as release 1 | Yes |
| `S/founded` holds the main file, its rename synced or not | Start | Syncs `S`, runs | Yes (model: kill, power, `runsync`) |
| `S/authority` holds an entry, and there is no founded main file | Start | Refused naming `S/authority`; nothing written | Yes (model host) |
| Nothing; `S` alone; `S/agent` or `S/producer` | A start; a kill or power loss at every step; two starts; a late start's three reads | Founds one founding's files, with no staging entry and no stale client | Pending job 261221-201217-aa137e (the journal's local run: 0 failures) |
| A leftover `S/.founding`, any part of it | Start | Emptied, then founds | Yes (model hosts, kill) |
| `S/founded` is a file, a link, or holds entries without the main file | Start | Refused naming it; nothing written | Yes (model hosts) |
| `S/founded` is an empty directory | Start | Founds onto it | Yes (model host) |
| `C` holds any role's file or any of the four `.new` names | Start | Founds; `C` byte-identical | Yes (model hosts and invariant) |
| Any crash state, plus an operator's file at a name in `C`, `S` or `S/founded` | Start | Founds, or refuses naming the file; the file is kept | Yes (model operator states) |
| `--system`, `S` absent | Start | Refused naming `S` | Yes (model host) |
| `--system`, `C` absent or read-only | Start | Founds | Yes (model hosts) |
| `--system`, run as root | Start | Founds a root-owned `S/founded` in the account's `S`; the unit then cannot open it | Not answered: N21 |
| `S/authority.history` holds files and `S/authority` is absent | Start | Founds beside the old history | Not answered: N22 |
| Any | `--status` | Never founds | Yes (C3 check) |
| Founded, `--system` | A local user's `detent get NAME --system` or `detent-agent --status --system` | No source; no generation line | No: B9 |
| `--system`, no main file in `C` | `detent-authority --status --system` by a user who cannot search `S` | Unspecified; release 1's idiom throws | No: B10 |
| `HOME` unset, `XDG_CONFIG_HOME` set | `detent-authority --status` | Locating `S` throws (`config.cc:65`) | No: B10 |

**The locked recheck and the order of the unlocked reads are sound.** Only an authority serving
from a durable `S/founded` writes `S/authority`, and the founded row comes before the `S/authority`
row. A start therefore reads `S/authority`, then the main file, then `S/founded`, and never refuses
beside a completing founding. The flock moves with the inode on the rename. A waiter that wakes on
the old inode finds that `lstat` no longer matches `fstat`, and starts again at step 3.

### 3. Who reads the founded files (risk 3)

| Reader | Runs as | Needs | Gets it |
|---|---|---|---|
| Authority unit, launchd job, rc.d script | The account | `S/founded/*` | Yes |
| Agent unit (`detent-agent.service:7`), launchd job (`org.detent.detent-agent.plist:36-37`), rc.d script (`detent_agent:12`) | The account | `S/founded/managed.json` and `tls/ca.pem` | Yes |
| `sudo -u detent detent set --system` and `sudo -u detent detent-authority --status --system` | The account | `producer.json` and the main file | Yes |
| `detent get NAME --system` by an application or a login user | Its own account | D3's gate in `S`, which defaults the generation directory | No: B9 |
| `detent-agent --status --system` by any local user (`services.md:20-22`) | Its own account | The same | No generation line: B9 |
| User mode, every platform | The user | Its own `S` | Yes |

Every mode is within File Permissions except the certificates' (N19):

- `S/founded` and `tls/` are `0700`.
- Every secret is `0600`, which `secret_file` admits (`config_trust_internal.hh:154-156`).
- The founded main file is `0600` and the account's, which the main-file row admits.

In macOS user mode `S` lies inside `C`, so `C/state/founded` holds secrets inside `C`. Security says
so, and the lookup reads there only through its new candidate.

### 4. The model (risk 2)

Probe 261221-202952-462907 gives each ablation's failure reasons, against what the design claims;
it is pending.

The model follows the code paths C3 builds, step for step:

1. The three unlocked reads.
2. Creating `S` and syncing its parent.
3. Opening the staging directory, taking the flock, and checking the inode.
4. The locked re-read.
5. Emptying a leftover.
6. Consensus's publish order: stage, sync before the last rename, and sync after it.
7. The rename and the sync of `S`.
8. The release 1 path's store creation, with its parent sync.

Its publish never creates `<name>.new` over a leftover, as consensus's `stage` would, but step 5
has already emptied the directory, so the two agree. Several things are not modelled:

- I/O failures. The state a failure leaves is a kill's, which step 5 handles.
- `PosixIO`'s ownership refusal.
- `S/authority.history`.
- Who can search `S`. This is the gap that matters: it is why the model cannot see B9 or B10.

Its `inconfig` ablation fails with `EACCES` where a strict unit gives `EROFS`. Either way founding
in `C` fails.

### 5. The split (risk 5)

Only C1 crosses into consensus:

- `found_ca` and `found_node`, the prefix builder, and a public `publish`, moved from Xapiand's
  `make_ca` and `found_cluster` (`identity.cc:232-273,357-389` at 0bb3ca326).
- Optional SANs for `Issuer` (`admission_join.h:740-745`).

C2 is Xapiand adopting C1. Detent uses completion's `lock_owner` (directory mode), reactor's
`seconds_to_expiry` (`reactor_tls.h:378-385`) and http's `client_tls` as they are. That is D239's
one mechanism, with Detent's staging rename on top by the lead's round 3 ruling.

The order holds: C1, C3, C5, C4, C7, C6, with C2 after C1. B9's fix lands in C5 (the shared load,
`main.cc:57-70`) and C7's e2e; B10's lands in C3 (`config.cc`). N17's test is among C3's checks
(design 353). The file sets omit some build and CI files the changes need (N20).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| B9 | yes | defect | this branch | Under `--system`, D3's gate is `/var/lib/detent/founded/managed.json` (`/var/db/detent/...` off Linux). It sits inside the authority's state directory, which is `0700` and the account's (`detent-authority.service:7,15-16`; `rc.d/detent_authority:16`; File Permissions, `configuration.md:173,178`). No local user except the account and root can search it. For them D3 never applies, so `managed` stays unset and the generation directory gets no default (`src/detent_agent/main.cc:65-68`). `detent get NAME --system` then exits 1 with "no source configured" (`main.cc:302-303`), and `detent-agent --status --system` loses its generation line (`main.cc:198`). Release 1's package gives every local reader that default through its public `detent-agent.json` (`0644`, root's; `cpack.cmake:24,53`; `config/detent-agent.json` names `managed_path`). File Permissions says "every local reader reads it" (`configuration.md:170`). C7 drops that file (design 267-270, 343). On a founded RPM, launchd or rc.d host, the documented system read (`services.md:60,112-119`; `shell-and-agent.md:116-122`; `docs/SERVICES.md:35,52`) therefore fails for every application account. D3 argues only for the agent (design 83-84), and C7's container e2e, run as root, would pass. | Probe 261221-202950-ca0465 (D3's gate under an unsearchable `S`); the lines cited | Options, recommended first. (a) Under `--system`, with nothing named, the generation directory defaults to the system agent's own: `default_agent_state_dir(true)` (`config.cc:78-86`), made `0755` by `detent-agent.service:15-16` and `rc.d/detent_agent:19`. No gate applies, because a `--system` read never starts an agent and needs nothing else. An absent agent gets the documented answer, "start it through its manager" (`docs/SERVICES.md:52`). D3's managed default stays the agent's, read as the account. Release 1 refuses that invocation, so the change is additive, and the frozen user-mode "no source" row (`operator/detent-get.txt:7`) is untouched. (b) Keep the RPM's public file, naming `managed_path` `/var/lib/detent/founded/managed.json`. That is release 1's mechanism, but N9 returns: a user-mode read inherits the file (`config.cc:99-102`). (c) The owner restricts system reads to the account and root. That is a Decisions row, not a fix. Tests: in C5, `detent get NAME --system` and `detent-agent --status --system`, run by a caller that cannot search `S`, read the system agent's generation; a non-root owner with `S` at `0000` stands in for that caller, as the probe does. In C7, the page's system-mode blocks run as an unprivileged user in the RPM container. | default managed path additive | Round 4's fix (D3's gate in the `0700` founded directory), kept by round 5 |
| B10 | yes | gap | this branch | D1 says the lookup's last candidate, `S/founded/detent-authority.json`, is "read only where release 1 refuses today (`main.cc:128` ...), so every release 1 invocation keeps its file" (design 34-36). D1 also says `--status` "finds a founded authority by the same lookup" (53-54). But `main.cc:128` exempts `--status` (`!settings.status &&`), which with no main file answers from defaults (`main.cc:325-337`). So `--status` reads the candidate where release 1 answers. The design does not say what a caller reads there when it cannot reach `S`. Release 1's lookup idiom, `std::filesystem::exists` (`config.cc:101,128`), throws there in two reachable cases. (1) `detent-authority --status --system` by a user who cannot search the `0700` `S`, with no main file in `C` (the authority runs with `--config` elsewhere, or not at all). The probe shows `exists` throwing `EACCES` there. (2) `--status` with an absolute `XDG_CONFIG_HOME`, no `XDG_STATE_HOME` and `HOME` unset. Release 1's lookup needs only `XDG_CONFIG_HOME` (`config.cc:17-20`), but locating `S` throws (`config.cc:55-65`). The exception exits 1 with a filesystem error (`main.cc:474-476`). Release 1 answers there: it probes over plain HTTP from defaults and prints its status, exiting 0 when that probe is answered (`main.cc:325-337`). | Probe 261221-202950-ca0465 (the candidate under an unsearchable `S`); the lines cited | In D1, every invocation that finds no main file reads the candidate, `--status` included; "release 1 refuses" becomes "release 1 finds no main file". Presence is tested by `symlink_status(p, ec)`. A state directory that the caller cannot locate or search reads as no candidate, so those invocations do what release 1 does; a start in that state is refused, since it cannot found there. C3 tests: `--status --system` with `S` unsearchable, and `--status` with `XDG_CONFIG_HOME` set and `HOME` unset, each give release 1's exit and output. | founding additive | Round 4's candidate (`C/founded`, `0700`) for case 1; round 5's move into `S` for case 2 |
| B1 | no | gap | this branch | Closed: the flock on `S/.founding`, the inode check, and the locked re-read. | Design 163-168; the model's `lock` ablation | C3's two-start hook test (design 353) | founding lifecycle | |
| B2 | no | gap | this branch | Closed: one rename commits, and the crash table answers every state. | Design 147, 175-186; the model's kill and power scenarios | C3's kill-at-each-write test | founding lifecycle | |
| B3 | no | gap | this branch | Closed: system founding per platform. B9 and N21 are new sites in system mode. | Design 230-293 | C3's RPM container; C7's e2e | system founding | |
| B4 | no | gap | this branch | Closed: D7 and its checks (N11, N12, N16). | Design 112-129, 351-353, 365-367 | | certificate lifetime | |
| B5 | no | defect | this branch | Closed for user mode. B9 is its class under `--system`. | Design 78-91; probe 261221-174422-69d1d2 | C5's checks | default managed path additive | |
| B6 | no | gap | this branch | Closed: C7 and the package e2e. | Design 343, 357 | C7's e2e | packaging one layout | |
| B7 | no | defect | this branch | Closed by construction. Consensus stages its `.new` names only in founding's own `S/.founding` (`admission_join.h:405-413,448-452`), and `C` is never written. The model's hosts put the four `.new` names in `C`, and they stay byte-identical. | Design 133-152; the model's `HOSTS` (27) | C3's check: a `C` holding the four `.new` names founds, and `C` is byte-identical | founding lifecycle | |
| B8 | no | defect | this branch | Closed by construction: nothing resumes. Every crash state plus an operator's file at each name of `C`, `S` and `S/founded` either founds or refuses naming the file, and the file is kept. | Design 180-186; the model's `scenario_operator` | C3's leftover and operator-file checks | founding lifecycle | |
| N1 | no | gap | this branch | Closed in round 2: concurrent first reads, the 180 s wait, and `--system` reads that start nothing. | Design 325-328 | | read-started agent | |
| N2 | no | gap | this branch | Closed: the order, and every Detent artifact before the tag. | Design 345-347 | | split complete | |
| N3 | no | gap | this branch | Closed: consensus, not pki; one prefix builder; `control.sock`. | Design 98-110, 337 | | one mechanism with Xapiand | |
| N4 | no | gap | this branch | Closed: `fenced_session` exits 1 naming the remedy. | Design 376-379 | | producer session recovery | |
| N5 | no | nit | this branch | Closed: C3 checks that `--status` never founds and that an explicit absent `--config` stays refused. | Design 353 | | founding lifecycle | |
| N6 | no | nit | this branch | Closed: the fixed principal `agent`. | Design 315, 325 | | founded credentials valid | |
| N7 | no | nit | this branch | Closed: the founded directory holds secrets, and on macOS it sits inside `C`. | Design 389-390 | | secrets placement | |
| N8 | no | defect | main | A hunt candidate in the journal, unchanged: the lookup's fallback to the system file. | Journal "Hunt candidates" | Hunt row for the lead | system configuration fallback | |
| N9 | no | gap | this branch | Closed for user mode: C7 drops the RPM's `detent-agent.json`. Under `--system`, that removal causes B9. | Design 267-270 | C7's user-mode RPM e2e | packaging one layout | |
| N10 | no | gap | this branch | Closed for starts. B10 is its class for `--status`. | Design 33-36 | C3's checks | founding additive | |
| N11 | no | gap | this branch | Closed: checks that the notAfters are equal. | Design 351, 353 | C1 and C3 tests | certificate lifetime | |
| N12 | no | defect | this branch | Closed: C3's start-time expiry warning. | Design 115-119, 353 | C3 test | certificate lifetime | |
| N13 | no | gap | this branch | Closed: the launchd and rc.d restart loop. | Design 272-274, 451 | | system founding | |
| N14 | no | gap | this branch | Closed: one mode per platform. | Design 446-451 | | packaging one layout | |
| N15 | no | nit | this branch | Closed: the model's scenarios are stated as they run. | Design 210-228; model 12-23 | | founding lifecycle | |
| N16 | no | gap | this branch | Closed: validity is founding's default, not a contract. | Design 120-129, 365-367 | | certificate lifetime | |
| N17 | no | gap | this branch | Closed: step 1 makes the lookup again, and C3 tests a start held after `process::parse`'s lookup. | Design 156-160, 353 | C3's read-order test | founding lifecycle | |
| N18 | no | nit | this branch | Closed. Presence is by `lstat`, so a link at `S/founded` is refused (design 47). `PosixIO` opens `S/.founding` with `O_NOFOLLOW` (`posix.h:94-104`). | Design 47; `posix.h:94-104` | C3's dangling-link check | founding lifecycle | |
| N19 | no | defect | this branch | The path table and C7's File Permissions row give `ca.pem` and `node.pem` mode `0644` (design 143, 282). Step 6 publishes the four identity files in one consensus `publish` through one `PosixIO` (design 170-171), and a `PosixIO` creates every file at its single artifact mode (`posix.h:78-89`). At `0644`, `stage` refuses the keys (`admission_join.h:415-416`). Xapiand's identity, the mechanism D239 reuses, is all `0600` (`Joined::save`, `admission_join.h:801-803`; Xapiand `identity.cc:380-383`). | The lines cited | Make the certificates `0600`, as Xapiand's are. `S/founded/tls` is `0700`, so `0644` exposes nothing more. The alternative is two publishes through two IOs. C3's `stat` mode check follows the text. | founded file modes | |
| N20 | no | gap | this branch | The file sets omit build and CI files the changes need. CMake lists sources and tests explicitly. C3's `founding.{hh,cc}` need `src/detent_authority/CMakeLists.txt` or `src/CMakeLists.txt:124-125`, and its `test_founding*` need `tests/detent_authority/CMakeLists.txt`. C4's `test_set*` need `tests/detent_agent/CMakeLists.txt`. C3's RPM-container check and C7's "a CI job" need a named workflow (`.github/workflows/rpm.yml` or `release-services.yml`). | `src/detent_authority/CMakeLists.txt:1-30`; `tests/detent_authority/CMakeLists.txt:1-25`; design 339-343 | Name those files in C3, C4 and C7. | split complete | |
| N21 | no | defect | this branch | Under `--system`, nothing checks that founding runs as `S`'s owner. A root start (`sudo detent-authority --system`) passes every row, because a `PosixIO` admits a directory root owns (`posix.h:109-112`). It founds a root-owned `S/founded` (`0700`) inside the account's `S` and serves as root. Afterwards the unit, as `detent`, cannot search that directory: the lookup throws, and the unit exits 1 every 2 s (`detent-authority.service:18-19`). systemd's `StateDirectory` ownership fix-up does not reach it, because `S` itself stays the account's. Release 1 already has this hazard for a root run's store (`service_runtime.cc:926-929`), so that half is a hunt candidate. | The lines cited; reasoned, not run | Under `--system`, founding requires the effective user to own `S`. Otherwise it is refused with `EX_CONFIG` naming `S`'s owner, before any write. C3 test: a start whose effective user does not own `S` writes nothing. | system founding principal | |
| N22 | no | gap | this branch | D1's lost-configuration row reads only `S/authority`. When `S/authority.history` holds files and `S/authority` is absent, founding goes ahead, and the release 1 path attaches the old history to the new store (`service_runtime.cc:946,985-988`). No crash leaves that state: release 1 creates both directories and syncs `S` before it writes either (`:923-944`). Only a partial removal does, and the design's own undo removes both (design 64-65). | The lines cited | The row reads both names. One C3 test. | lost configuration | |
| N23 | no | nit | this branch | The lifecycle preamble says founding creates nothing in `C`, "not `C` itself" (design 134). In macOS user mode `S` is `C/state` (`config.cc:59-60`), so founding creates `C` when it is absent. Yet D1 says "that one directory" (design 50-51), and C3's check says "only `C/state`" (353). Release 1's agent does the same through `provision_directory`, which creates every missing ancestor at the store's mode and syncs each parent (`directory.cc:73-129`). | The lines cited | State this in the preamble. C3 creates `S` through `provision_directory`, release 1's one way, rather than a new mkdir and parent sync. | founding lifecycle | |
| N24 | no | nit | this branch | C7 runs the brew service's agent with no `--config` (design 343). launchd does not hand the shell's `XDG_*` variables to it. So when the shell sets `XDG_STATE_HOME`, founding goes where the service never looks. The service then repeats "no source configured" under `keep_alive` (`detent.rb:57-62`), and `detent get` starts its own agent. | The lines cited | C7's caveats say so, or the service names the state directory. | packaging one layout | |

Blocking: yes or no. Kind: defect (wrong behavior), gap (unproven claim or missing test), nit. A
failing probe is blocking until root-caused to a finding whose fix has a fails-without test. A
finding that would remove or narrow user-visible behavior offers options, including keeping it,
and is never blocking. Introduced: `this branch` or `main`, required on a blocking row; a `main` row
blocks nothing and is listed as a hunt candidate, a hunt row for the lead. Class: the invariant the
finding belongs to, in a few words; a blocking finding whose Class an earlier round on this lens had
opens the converge item at once. Regression: the round whose fix introduced it, "" when it was always
there.

## Not run

- These jobs were still queued at 20:51, when this round ended, behind the host's light holds:
  - the model job 261221-201217-aa137e;
  - probes 261221-202950-ca0465 and 261221-202952-462907.

  B9 and B10 stand on the lines they cite. The next round reads these three results first: a
  failing probe is blocking until it is root-caused, and A3 waits on the model job.
- Nothing is built. Every test named belongs to C3, C5 or C7.
- The probe stands in for another account with a non-root owner at mode `0000`; it never runs as a
  second account. It runs release 1's idiom, not C3's code, which is not written yet.
- N21 is reasoned from the unit, `posix.h` and the lookup; I did not run it as root.
- systemd, launchd, rc.d and brew services were not run. Neither was rename or flock on a directory
  under Linux: C3's check runs them on Linux CI.
- `campaign status` shows no CI run and no docs check at ee9efd05. The diff is design-only.
- Session title: this is a subagent run, not a `claude -n` session.
