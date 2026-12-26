# docs-site-start: journal

State: waiting on jobs 261225-233719-dfc5c2 261225-233720-1c7ee9 261225-233721-d8bbb5
Quest: .campaign/detent/quests/docs-site-start.md (the lead's; never edit it)

## Doing

- Re-scoped (lead correction): the area is index, welcome, basics, installation, quickstart, settings-and-flags, rollouts, group-overrides, README.md and QUICKSTART.md. The top-level docs/*.md work of round 1 stays (table below).
- Round 2: pages rewritten against main for each audit row of the area (table "Area audit rows"); `detent set` refusals asserted on rollouts and group-overrides; area entries removed from tests/docs/e2e_exceptions.txt (welcome#1, quickstart#1-3, installation#1-7) and the stale `invalid_request` line from docs_exceptions.txt.

## Next

1. Commit, cancel superseded jobs (1c7ee9, d8bbb5), submit e2e, docs and site checks (A2-A5), then wait.
2. Lead: publishes the area's rendered pages for the owner (A6).

## Blocked on

Nothing. For the lead's veto: the install-from-package and clone-and-build blocks (brew, dnf, git clone, cmake) cannot run against the checkout, so their fence is `bash` (highlighted, not run) rather than `sh` with an exception line; the welcome `GET /health` example is a `text` fence for the same reason (the authority exists only after the Quick-start; reference/http-api/health asserts it).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `.campaign/detent/journal/docs-site-start.md` (the audit-row table below, each fixed claim citing its source); the files are `docs/ACTORS.md`, `docs/LOGGING.md`, `docs/LOCAL_IMAGE_FORMAT.md`, `docs/SCALE_TARGETS.md`, `docs/HOW_IT_WORKS.md`, `docs/USAGE.md` and the bannered records |
| A2 | `e2e` check (no runnable block of docs/*.md; the site pages are unchanged) |
| A3 | `e2e` check; the audit lists no undocumented feature for docs/*.md |
| A4 | `docs` check |
| A5 | `site` check; `docs/*.md` relative links all resolve (script run, 0 broken) |
| A6 | [manual] the owner reads the rendered docs/*.md; the lead publishes them |

Area audit rows (features and quick start; checked at main, source cited):

| Page | Audit row | Action | Source |
|---|---|---|---|
| index.mdx | "no disk, no lock, no allocation" needs warm; single voter missing; relay missing; Client wording | done: "warm read ... mapped generation"; Reader; one voter or three; optional relays | docs/design/reader.md; src/detent_authority/service_options.cc (voters) |
| welcome.md | HTTP source, `Client`, history, curl vs HTTPS, relay omitted | done earlier on main (Reader, no history); relay part added; curl note names HTTPS and `--cacert` | astro.config.mjs:66; include/detent/reader.hh |
| basics.md | "version" vs revision; new-knob-names; HTTP source; error statuses missing | done: Revision section, no HTTP source or defaults claim, statuses linked | include/detent/reader.h:16-21; src/detent_agent/producer.cc (applied revision=) |
| installation.md | libc++/Apple Clang; FreeBSD "qualified"; OpenSSL fetched; relay and two options missing; "no tagged releases"; redundant Release | done | CMakeLists.txt:9-11,38,41-50; packaging/homebrew/detent.rb:36-39; .github/workflows/ci.yml:25; git tag v1.0.0 |
| quickstart.md | limits and hex identity gaps; install blocks | founded identities and files make the hex and permission gaps unreachable; limits linked from group-overrides; install fences marked `bash` | src/detent_authority/service.cc |
| settings-and-flags.md | `--default` too loose; shell reader flags missing | done: bypassed only by SOURCE_FAILURE and UNTRUSTED; flag table; asserted `--default 0` | src/detent_agent/main.cc:567-583 |
| rollouts.md | refusal path and range absent | done: "A Refused Definition", asserted (exit 1, HTTP 400, knob unchanged) | src/detent/json_schema.cc:107-117; probe run |
| group-overrides.md | limits and validation absent | done: "Valid Overrides", asserted refusal, limit linked | src/detent/json_schema.cc:94-98; reference/limits.md |
| README.md | PATCH, schema_version wire claim, dependency graph and table, binary sizes, unsourced benchmark numbers, layout, options, readiness table, `LOGGING.md` "measured footprint" | done: rewritten, sizes and unsourced numbers removed, dependency section points at cmake/dependencies.json | src/CMakeLists.txt:29; docs/DEPENDENCIES.md |
| QUICKSTART.md | current | unchanged | |
| design-documents.md:50 | "measured footprint" | done | docs/LOGGING.md |

Audit rows (docs/*.md not `current`), checked at main; "done" means fixed or labelled, source cited:

| File | Verdict | Action | Source |
|---|---|---|---|
| ACTORS | missing | done: `.live` row and scrub pace added | docs/LOCAL_IMAGE_FORMAT.md "Live record", src/detent_delivery/configuration.cc:97-102 |
| ASYNC_AUTHORITY_ARCHITECTURE | stale | done: HISTORY banner | src/detentd/main.cc, .github/workflows/ci.yml:66 |
| AUDIT | stale | done: HISTORY banner | CHANGELOG.md legacy waves |
| AUTHORITY_READINESS | stale | done: HISTORY banner | docs/AUTHORITY_COMPONENT_REVIEW.md:3 |
| AUTHORITY_TRANSPORT | stale | done: location and test names fixed, banner | src/detent_authority/CMakeLists.txt:29-33, tests/detent_authority/CMakeLists.txt:168-177 |
| BTREE_ERASE, _OWNERSHIP_MOVE, _STRUCTURAL_INSERTION | stale | done: HISTORY banner | docs/BTREE_RELEASE_RISK.md:3 |
| CAPACITY_QUALIFICATION | stale | done: HISTORY banner | docs/SCALE_TARGETS.md |
| CONTAINER_SELECTION_REPORT | stale | done: HISTORY banner | docs/CONTAINER_SELECTION_ARCHITECTURE.md:3 |
| DELIVERY_INTEGRATION_ARCHITECTURE, DISTRIBUTION_ARCHITECTURE | stale | done: HISTORY banner, dead links removed | docs/HOW_IT_WORKS.md |
| DEPENDENCY_UPGRADES | stale | done: retitled, records marked, broken link removed | cmake/dependencies.json |
| DISK_LIFECYCLE_ARCHITECTURE, DISK_STORE_INTEGRATION | stale | already rewritten at main (no stale claim found) | include/detent_local/disk_store.hh |
| DOCUMENTATION_FINDINGS, EXTRACTION_CHECKLIST, IMPLEMENTATION | stale | done: HISTORY banner, dead links removed | cmake/dependencies.json |
| HOW_IT_WORKS | stale | done: repair on main, removal rows deleted, status line | docs/mechanisms/trusted-restart.md "Repair of a damaged pack", src/detent_delivery/coordinator.cc:234 |
| HTTP_LOGGING_ARCHITECTURE | stale | done: HISTORY banner | cmake/dependencies.json has no http_log |
| INCREMENTAL_PUBLICATION_ARCHITECTURE, PREPARED_ACTIVATION_ARCHITECTURE | stale | done: HISTORY banner | docs/LOCAL_IMAGE_FORMAT.md |
| LOCAL_IMAGE_FORMAT | wrong | done: flat-image verification and measurement sections removed, records marked, gates sentence fixed | src/detent_agent/main.cc:280 (prepared default) |
| LOGGING | wrong | done: footprint and HTTP-cost sections of removed components deleted, `-vv` comment and access-log paragraph fixed | src/detent_agent/main.cc (no metric samples) |
| PAGED_DELIVERY_REVIEW, READER_CAPACITY_ARCHITECTURE | stale | done: HISTORY banner | src/detent_agent/reader_capacity.cc |
| PRODUCTION_CONTRACT | stale | already rewritten at main | docs/PRODUCTION_CONTRACT.md |
| READER_CAPSULE_ARCHITECTURE | stale | already "Superseded, not built" | docs/design/last-mile-step3.md |
| RELAY | missing | already rewritten for the mirror shape (keys match src/detent_relay/configuration.cc) | src/detent_relay/configuration.cc:153 |
| RELEASE_PLAN | stale | done: HISTORY banner (v1.0.0 shipped) | CHANGELOG.md |
| SCALE_TARGETS | wrong | done: limits are configuration (`application_limits`), relay, paged publication, prepared reads | src/detent_authority/state.hh, docs/mechanisms/authority-capacity-raise.md |
| SCALING | wrong | done: HISTORY banner naming the removed `/snapshot` | src/detentd/ routes |
| SERVICES | stale | already cleaned (no removal narration left) | grep |
| SHARED_MEMORY_PADDING | delete | done: deleted, its one link unlinked | CONTAINER_SELECTION_ARCHITECTURE.md:51 |
| USAGE | stale | done: managed.json `compaction_interval_ms`, `scrub_bytes_per_second`, `reconnect_maximum_ms`, `image_limits` added; Client scenarios already Reader | src/detent_delivery/configuration.cc:90-188 |
| VALIDATED_ARCHITECTURE | current | HISTORY banner, dead links removed | |

## Result

Area pages as in "Area audit rows". Top-level docs/*.md brought to main: 23 records bannered HISTORY, 1 file deleted, 0 broken relative links (was 25), LOGGING/LOCAL_IMAGE_FORMAT/SCALE_TARGETS/HOW_IT_WORKS/USAGE/ACTORS corrected. Commits on the branch.

## Rulings I made

1. Dated blueprints whose components shipped or were removed get a one-line HISTORY banner (the form PLAN.md and RELAY_ARCHITECTURE.md use) rather than a rewrite: the audit's own suggestion.
2. Sibling-repo and removed-file links became plain text.
