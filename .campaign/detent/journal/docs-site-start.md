# docs-site-start: journal

State: waiting on jobs 261225-233719-dfc5c2 261225-233720-1c7ee9 261225-233721-d8bbb5
Quest: .campaign/detent/quests/docs-site-start.md (the lead's; never edit it)

## Doing

- Scope per the lead: top-level docs/*.md only (AUTHORITY_ARCHITECTURE.md excluded). Merged main (v1.0.0). Every audit row for docs/*.md checked against the tree at main; no site page, README.md or QUICKSTART.md changed, so the Quick-start stays as written.

## Next

1. Lead: publishes the rendered docs/*.md for the owner (A6); site pages, README.md and QUICKSTART.md are outside the narrowed file set.

## Blocked on

Nothing. For the lead (other quests' files): `README.md:339` and `site/src/content/docs/architecture/design-documents.md:50` still describe LOGGING.md as carrying "measured footprint", which this round removed (it measured the removed distributor and unmanaged agent).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `.campaign/detent/journal/docs-site-start.md` (the audit-row table below, each fixed claim citing its source); the files are `docs/ACTORS.md`, `docs/LOGGING.md`, `docs/LOCAL_IMAGE_FORMAT.md`, `docs/SCALE_TARGETS.md`, `docs/HOW_IT_WORKS.md`, `docs/USAGE.md` and the bannered records |
| A2 | `e2e` check (no runnable block of docs/*.md; the site pages are unchanged) |
| A3 | `e2e` check; the audit lists no undocumented feature for docs/*.md |
| A4 | `docs` check |
| A5 | `site` check; `docs/*.md` relative links all resolve (script run, 0 broken) |
| A6 | [manual] the owner reads the rendered docs/*.md; the lead publishes them |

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

Top-level docs/*.md brought to main: 23 records bannered HISTORY, 1 file deleted, 0 broken relative links (was 25), LOGGING/LOCAL_IMAGE_FORMAT/SCALE_TARGETS/HOW_IT_WORKS/USAGE/ACTORS corrected. Commits on the branch.

## Rulings I made

1. Dated blueprints whose components shipped or were removed get a one-line HISTORY banner (the form PLAN.md and RELAY_ARCHITECTURE.md use) rather than a rewrite: the audit's own suggestion.
2. Sibling-repo and removed-file links became plain text.
