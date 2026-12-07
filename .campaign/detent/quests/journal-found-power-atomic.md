# journal-found-power-atomic: A found is all-or-nothing under a plain-mode power cut

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-found-power-atomic`.

## Outcome

Xapiand's ask (msg-624, from strata-refound-build T2 at strata:c43ae091; pins journal:dbd0dc4, consensus:4dedd18, faultlab:0d1d33d). consensus create_from_capture over journal Store::found is not all-or-nothing under a plain-mode power cut: strata's group_refound_test 'crash plain two power distinct' (two devices, distinct ids) fails at journal cuts 53-74 of 75, at both ack levels. Cuts 53-55 leave the target id 'lost' in the host's table; cuts 56-74 leave a journal store that fences on recover ('storage fenced outside worker'). Full mode, kill, one disk and equal ids all pass. The consumed contract: a cut found leaves the host without the group or with it whole. After this quest a found is atomic under plain-mode power cuts in every mode (for example, a found's own writes flush the device in every mode, since founding is rare), and the host's table never records an id the store cannot recover. Fold in the open follow-ups: journal-store-found's unpublished founding slot, and create-from-capture's 'lost' state documented.

## Acceptance criteria

- A1 The cause named from a reproduction at the pins: which write or flush order lets a plain-mode cut land between the store's commit point and the device, at cuts 53-55 and at 56-74 (a journal-side power-cut test, two devices, distinct ids, plain mode, every cut).
- A2 The fix (the journal-side test covers one device and two devices, distinct ids, plain mode; strata's 'crash plain one power distinct none, seed 1' failed at index cuts 72 and 79-85+ with 'storage fenced outside worker', job 261202-065217-22393c, msg-628): every cut of that test leaves the store without the group or with it whole, and the host's table agrees, at both ack levels; checked by value per cut. A `--fails-without` job at the fix's parent fails it.
- A3 A plain-mode power-cut row in the found's crash table (C5) and in docs/mechanisms/; the cost of any added flush measured per found (strict, before and after) and stated.
- A4 Full mode, kill, one disk and equal ids still pass (the existing crash tests), and strata's group_refound_test passes with journal pinned at the fix (a job with --ref), except its equal-id plain power cases: their remaining failures are the delete's torn shard (journal-delete-power-atomic owns them), shown by cut with jobs (the found's cuts gone at the fix; the delete's cuts pass with a flush before each commit's renames).
- A5 The suite, the sanitizers and CI pass.

## Contracts

journal Store::found's atomicity under power cuts in every mode (consumed by consensus create_from_capture and by Xapiand's strata). If the table side needs a consensus change, say so in the journal and the lead opens its quest.

## Decisions

Lead, 2026-12-02: A4's strata equal-id plain power cases move to journal-delete-power-atomic (A1b); the found's own cuts are gone at the fix and the rest are the delete's tear. Xapiand bumps its journal pin after the delete fix lands, not between.
Lead, 2026-12-02: taken for Xapiand under D182's pattern. Founding is rare, so a device flush per found is acceptable if its cost is measured.

## May land early

The reproduction test, marked expected to fail.

## Tasks

One contributor: implementation, strong tier, high effort; one durability review (correctness lens too).
