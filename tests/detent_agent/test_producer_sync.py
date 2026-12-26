"""detent set's state-file saves, call by call (docs/mechanisms/producer-state.md, "The state file").

TWIN (detent-agent's test-only build) logs each sync call and rename that succeeded to
DETENT_SET_SYNC_LOG. Every save is one ordering of the file ahead of its rename and one durable
sync of S/producer after it: on macOS F_BARRIERFSYNC, the rename, F_FULLFSYNC (one device flush
per save); on Linux fsync, the rename, fsync. Cases run on test_set.py's founded authority.
Prints one PASS or FAIL line per check; exits 1 on any FAIL.
Usage: test_producer_sync.py DETENT DETENT_AUTHORITY TWIN
"""

from __future__ import annotations

import shutil
import signal
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_set
from test_set import Case, check

DURABLE = "full" if test_set.APPLE else "fsync"
ORDERED = "barrier" if test_set.APPLE else "fsync"
SAVE = [f"{ORDERED} file", "rename file", f"{DURABLE} directory"]
CREATED = [f"{DURABLE} directory", f"{DURABLE} parent"]


def logged_set(
    case: Case, name: str, definition: str, **env: str
) -> tuple[subprocess.CompletedProcess[str], list[str]]:
    """Runs TWIN set NAME DEFINITION with a fresh sync log: its result and the log's lines."""
    log = case.root / "sync.log"
    log.unlink(missing_ok=True)
    result = case.run("set", name, definition, program=test_set.twin, env={"DETENT_SET_SYNC_LOG": str(log)} | env)
    return result, log.read_text().splitlines() if log.exists() else []


def saves() -> None:
    case = Case("saves")
    try:
        case.found()
        first, calls = logged_set(case, "svc:first", '{"default":1}')
        check(
            "the first set: applied revision=1", (first.returncode, first.stdout) == (0, "applied revision=1\n"), first
        )
        check(
            f"the first set: S/producer created and synced, then four saves of {SAVE}",
            calls == CREATED + SAVE * 4,
            calls,
        )
        second, calls = logged_set(case, "svc:second", '{"default":2}')
        check(
            "a set with a session: applied revision=2",
            (second.returncode, second.stdout) == (0, "applied revision=2\n"),
            second,
        )
        check(f"a set with a session: two saves of {SAVE}, one durable sync each", calls == SAVE * 2, calls)
        check(
            "each save's one durable sync is the last, after the rename",
            [line for line in calls if line.startswith(DURABLE)] == [f"{DURABLE} directory"] * 2,
            calls,
        )
        killed, calls = logged_set(case, "svc:killed", '{"default":3}', DETENT_SET_STOP_AT="persisted")
        check(
            "killed after the request's save: the save complete, durable before the send",
            killed.returncode == -signal.SIGKILL and calls == SAVE,
            (killed, calls),
        )
        rerun, calls = logged_set(case, "svc:killed", '{"default":3}')
        check(
            "the same set again: the kept request settled, then a save and a settle of its own",
            rerun.returncode == 0 and rerun.stdout.startswith("no_change revision=") and calls == SAVE * 3,
            (rerun, calls),
        )
    finally:
        case.close()


def main() -> int:
    test_set.detent, test_set.authority, test_set.twin = (Path(a).resolve() for a in sys.argv[1:4])
    for program in (test_set.detent, test_set.authority, test_set.twin):
        if not program.exists():
            print(f"setup: {program} is missing")
            return 2
    Path(".scratch").mkdir(exist_ok=True)
    test_set.scratch = Path(tempfile.mkdtemp(prefix="sync.", dir=".scratch")).resolve()
    try:
        saves()
    finally:
        shutil.rmtree(test_set.scratch, ignore_errors=True)
    return 1 if test_set.failures else 0


if __name__ == "__main__":
    sys.exit(main())
