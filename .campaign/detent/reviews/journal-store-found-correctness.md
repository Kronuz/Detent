# journal-store-found review: correctness

Commit: journal:cbb84755dd845a725d93ec0a8bf088cffa9687ed
Verdict: CHANGES
Date: 2026-12-01

One review covers both lenses: evidence, probes, answers and findings are in
[journal-store-found-durability.md](journal-store-found-durability.md). Its findings, repeated:

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | After a failed publication turn whose record reached the disk, `found` of the id on the failed loop is accepted and removes the publication's artifacts; the reopen reads `stored` and recover fails. | 261201-205650-a55014; host.h:278-279 vs 349 | `create_group` refuses with EIO on a failed loop, as `delete_group` does; test with fails-without. |
| N2 | no | gap | An unpublished founding reopens `lost`, not `none`, under log damage. | 261201-205657-20758b | Owner's call; doc line. |
| N3 | no | nit | Abandoned founding's entry and orphans persist until the id is used again. | 261201-205657-20758b | None needed. |
| N4 | no | nit | cbb8475: a created group whose first turn failed reads `none` after release, before settle (main: `stored`). | 261201-205652-d7751b, 261201-205655-a3c8dc | Optional CHANGELOG wording. |
| N5 | no | nit | The mutant fails through an exception, not the value check, in the right window. | 261201-204107-31cb41 | None needed. |
| N6 | no | defect (pre-existing, out of scope) | At main, one flipped byte in an acknowledged block's first sector reads as absent with no damage reported. | 261201-205659-e9d4fd | Separate turn-log quest. |
