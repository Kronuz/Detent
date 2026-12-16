> Status: CURRENT (2026-12-16) how `detent-authority` refuses a directory of a storage format it does not read, read from `src/detent_authority/service_runtime.cc`.

# Format refusal

A voter reads the storage formats its release reads: release 1 reads format 2. A voter started on a
directory of another format exits nonzero with a named error before its journal opens, and changes
nothing; it does not replay, fence and wait.

## The stamp

`storage_format` in `service_runtime.cc` names the format this build reads and writes. A new authority
directory is stamped before its journal exists: the file `format` beside the history files
(`<directory>.history/format`) holds `detent authority storage format N`, written to a temporary
file, synced, renamed, and the directory synced. The stamp sits outside the journal directory so
the journal's inventory never counts it, and outside the history inventory (`history_name` does
not match it, so the collector and the peer reader never touch it).

`check_storage_format` runs at startup, before the node opens the journal:

1. A stamp equal to `storage_format` starts normally.
2. A stamp of another number (format 1, or a newer one), or one that does not parse, is refused
   naming the stamp found.
3. No stamp and no journal (`manifest`) is a new directory and is stamped.
4. No stamp and an existing journal is unknown, and its content decides. The node replays it. If
   recovery fails before admission (an image of another magic, a committed entry that does not
   apply and fences, a history that does not restore), the directory is format 1 and is refused
   naming it and the failure. If recovery succeeds, the directory reads as format 2 and is
   stamped before admission.

A stamped refusal reads `authority storage format error: <directory> is in storage format N; this
build reads storage format 2; run a Detent release that reads format N (the directory is unchanged)`,
and an unreadable stamp `authority storage format error: <directory> has an unreadable format stamp;
this build reads storage format 2 (the directory is unchanged)`. Both run before the journal opens,
so the journal and history directories are byte-identical afterwards. An unstamped journal that does
not replay reads `... is in storage format 1 (no format stamp, and it does not read as format 2:
<failure>); this build reads storage format 2; run a Detent release that reads format 1`; that check
replays, so the message makes no claim about the directory. No refusal suggests deleting anything:
the directory is the cluster's acknowledged state, and the remedy is the release that reads it. The
service constructor throws the error, and `detent-authority` prints it and exits 1.

## Startup failures settle the constructor

`Service::run` settles the constructor's `ready` promise with any failure between the runtime's
start and admission (a corrupt manifest, a failed history restore, an application replay that
fences), so the constructor throws and `detent-authority` exits nonzero. After admission `ready` is already
settled and the same handler fences the service.

## Format numbers

| Format | Directories |
|---|---|
| 1 | Written before `Detent:53abd637` (image magic `DTAIMG01`, no namespace directory), among them the journals of 2026-10-23. Refused. |
| 2 | Release 1 reads and writes it. Current. |

## Changing the format

Every change to a stored or replicated byte (a magic, a command, image, history or layout field, the
encoding of a value) takes two releases ([upgrade and
rollback](../DEPENDENCY_UPGRADES.md#upgrade-and-rollback)):

1. Release K reads formats F and F', accepts either stamp, and stamps and writes F.
2. Release K+1 stamps and writes F', and still reads F.

So a one-release rollback always finds a stamp its release reads. A directory two formats away, or
a change that skipped the two steps, is refused by the stamp, before the journal opens, and the
remedy the message names is the release that reads it. A change a replay reads without failing is
not detected in an unstamped directory, so the stamp is what keeps a stamped one honest. A pinned
library's own format (the journal's turn-log version, consensus's hello range and feature level)
refuses a newer format as unsupported, never as damage.

## Tests

`tests/detent_authority/test_format_refusal.cc` (`test_authority_format_refusal`) starts voters on
a stamped format 2 directory (opens), the same directory with its stamp removed (opens and is
stamped), stamps of 1 and 3 and an unreadable stamp (each refused with its exact text), and a
corrupt manifest, stamped (the start settles with its error) and unstamped (refused as format 1).
Every refusal leaves the journal and history directories byte-identical: the test compares each
entry's type, mode and bytes before and after. Each start runs under a 20 s watchdog.
