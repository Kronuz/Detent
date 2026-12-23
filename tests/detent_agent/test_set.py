"""detent set, the producer command, as one user (design quickstart-zero-config.md C4; D5, R1, R2).

A founded authority of one per case (a fresh HOME, its own port), whose founded producer.json and
managed.json are given that port. TWIN is detent's test-only build that stops (DETENT_SET_STOP_AT)
or holds (DETENT_SET_HOLD_AT) at a named phase. Root and a second login user are
test_set_container.sh's. Prints one PASS or FAIL line per check; exits 1 on any FAIL.
Usage: test_set.py DETENT DETENT_AUTHORITY TWIN
"""

from __future__ import annotations

import json
import os
import shutil
import signal
import stat
import subprocess
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
from ports import lease_ports, release_ports  # noqa: E402

APPLE = sys.platform == "darwin"
SOURCES = "producer_path in detent-agent.json or DETENT_PRODUCER_CONFIG"
detent = Path()
authority = Path()
twin = Path()
scratch = Path()
failures: list[str] = []


def check(name: str, condition: bool, detail: object = "") -> None:
    if condition:
        print(f"PASS {name}")
    else:
        failures.append(name)
        print(f"FAIL {name}: {detail}")


def snapshot(root: Path) -> list[tuple[str, int, str]]:
    """Every entry beneath ROOT, ROOT included: its path, mode and type, for "entry for entry"."""
    if not os.path.lexists(root):
        return []
    entries = []
    for directory, dirs, files in os.walk(root):
        for name in ["", *dirs, *files] if Path(directory) == root else [*dirs, *files]:
            path = Path(directory) / name if name else Path(directory)
            status = path.lstat()
            entries.append((str(path), stat.S_IMODE(status.st_mode), "d" if stat.S_ISDIR(status.st_mode) else "f"))
    return sorted(entries)


class Case:
    """One host: a fresh HOME, a closed environment, its own port and runtime directory."""

    def __init__(self, name: str) -> None:
        self.root = scratch / name
        self.home = self.root / "home"
        self.home.mkdir(parents=True, mode=0o700)
        self.runtime = self.root / "run"
        self.port = lease_ports(1)[0]
        self.env = {"PATH": "/usr/bin:/bin", "HOME": str(self.home), "DETENT_RUNTIME_DIR": str(self.runtime)}
        if APPLE:
            self.state = self.home / "Library" / "Application Support" / "Detent" / "state"
        else:
            self.state = self.home / ".local" / "state" / "detent"
        self.founded = self.state / "founded"
        self.started = False

    def run(self, *args: str, program: Path | None = None, env: dict[str, str] | None = None,
            timeout: float = 120) -> subprocess.CompletedProcess[str]:
        environment = self.env | (env or {})
        environment = {k: v for k, v in environment.items() if v is not None}
        return subprocess.run([str(program or detent), *args], env=environment, capture_output=True, text=True,
                              timeout=timeout)

    def found(self) -> None:
        """Founds and starts the authority; gives the founded credentials this case's port."""
        result = self.run("--daemonize", "--port", str(self.port), "--runtime-dir", str(self.runtime),
                          program=authority)
        if result.returncode:
            raise RuntimeError(f"setup: founding exited {result.returncode}: {result.stderr}")
        self.started = True
        for name in ("producer.json", "managed.json"):
            self.edit(self.founded / name, port=self.port)

    def edit(self, path: Path, **fields: object) -> None:
        document = json.loads(path.read_text()) | fields
        staged = path.with_name(path.name + ".edit")
        staged.write_text(json.dumps(document))
        staged.chmod(0o600)
        staged.replace(path)

    def credential(self) -> dict[str, object]:
        return json.loads((self.founded / "producer.json").read_text())

    def stop(self) -> None:
        for pid_file in self.runtime.glob("*.pid"):
            text = pid_file.read_text().strip()
            if not text.isdigit():
                continue
            pid = int(text)
            try:
                os.kill(pid, signal.SIGTERM)
            except ProcessLookupError:
                continue
            deadline = time.monotonic() + 15
            while time.monotonic() < deadline:
                try:
                    os.kill(pid, 0)
                except ProcessLookupError:
                    break
                time.sleep(0.05)
            else:
                os.kill(pid, signal.SIGKILL)

    def close(self) -> None:
        self.stop()
        release_ports([self.port])
        for path in [self.root, *self.root.rglob("*")]:
            if path.is_dir() and not path.is_symlink():
                path.chmod(0o700)
        shutil.rmtree(self.root, ignore_errors=True)


def read_until(case: Case, name: str, value: str, seconds: float = 30) -> bool:
    """detent get NAME prints VALUE within SECONDS: the running agent delivers a later revision."""
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        if case.run("get", name).stdout == value + "\n":
            return True
        time.sleep(0.1)
    return False


def set_then_get() -> None:
    case = Case("set-then-get")
    try:
        case.found()
        result = case.run("set", "search:max_results", '{"default":25}')
        check("set prints applied revision=1", (result.returncode, result.stdout, result.stderr) ==
              (0, "applied revision=1\n", ""), result)
        cluster = case.credential()["cluster"]
        modes = [stat.S_IMODE(p.lstat().st_mode) for p in (case.state / "producer", case.state / "producer" / cluster)]
        check("S/producer 0700, its state file 0600", modes == [0o700, 0o600], [oct(m) for m in modes])
        got = case.run("get", "search:max_results")
        check("set then get reads 25", (got.returncode, got.stdout) == (0, "25\n"), got)
        again = case.run("set", "search:max_results", '{"default":25}')
        check("the same definition again: no_change, the session reused",
              (again.returncode, again.stdout) == (0, "no_change revision=1\n"), again)
        delete = case.run("set", "search:max_results", "null")
        check("null deletes", (delete.returncode, delete.stdout) == (0, "applied revision=2\n"), delete)
        bad = case.run("set", "search:max_results", '{"default":"x"}')
        check("an invalid definition exits 1, nothing consumed", bad.returncode == 1 and "refused: HTTP 400" in bad.stderr, bad)
        after = case.run("set", "search:max_results", '{"default":7}')
        check("the next set after a 400 takes the sequence it left", (after.returncode, after.stdout) ==
              (0, "applied revision=3\n"), after)
        shape = case.run("set", "search:max_results", "25")
        check("a definition that is no object or null exits 1 before any request",
              shape.returncode == 1 and "DEFINITION must be a knob definition" in shape.stderr, shape)
        bare = case.run("set", "max_results", '{"default":1}')
        check("a name without a namespace exits 1", bare.returncode == 1 and "NAMESPACE:KEY" in bare.stderr, bare)
    finally:
        case.close()


def kill_retry() -> None:
    """A kill after the request persists: the next set sends it first, same sequence, applied once."""
    case = Case("kill-retry")
    try:
        case.found()
        for phase in ("answered", "persisted"):
            killed = case.run("set", f"svc:{phase}", '{"default":1}', program=twin, env={"DETENT_SET_STOP_AT": phase})
            if killed.returncode != -signal.SIGKILL:
                check(f"killed at {phase}", False, killed)
                continue
            rerun = case.run("set", f"svc:{phase}", '{"default":1}')
            first = "detent: the request left in flight (sequence "
            check(f"killed at {phase}: the same set again sends the request first, applied once",
                  rerun.returncode == 0 and rerun.stderr.startswith(first) and ": applied revision=" in rerun.stderr
                  and rerun.stdout.startswith("no_change revision="), rerun)
        # Another definition after a kill: the request in flight keeps its sequence, the new one takes the next.
        for phase in ("answered", "persisted"):
            killed = case.run("set", f"svc:next-{phase}", '{"default":1}', program=twin, env={"DETENT_SET_STOP_AT": phase})
            rerun = case.run("set", f"svc:next-{phase}", '{"default":2}')
            revisions = [int(text.split("revision=")[1]) for text in (rerun.stderr, rerun.stdout) if "revision=" in text]
            check(f"killed at {phase}, then another definition: both applied, in order",
                  killed.returncode == -signal.SIGKILL and rerun.returncode == 0 and len(revisions) == 2
                  and revisions[1] == revisions[0] + 1 and ": applied revision=" in rerun.stderr
                  and rerun.stdout.startswith("applied revision="), rerun)
            check(f"killed at {phase}: get reads the later definition", read_until(case, f"svc:next-{phase}", "2"))
        # The outcome unknown at the deadline: exit 75, the request kept, sent first once the authority answers.
        case.stop()
        unknown = case.run("set", "svc:late", '{"default":9}', program=twin, env={"DETENT_SET_DEADLINE_MS": "1500"})
        check("the authority down: exit 75, the request kept",
              unknown.returncode == 75 and "the outcome is unknown at the deadline" in unknown.stderr, unknown)
        restart = case.run("--daemonize", "--port", str(case.port), "--runtime-dir", str(case.runtime), program=authority)
        resumed = case.run("set", "svc:late", '{"default":9}')
        check("the authority back: the kept request applied, then no_change",
              restart.returncode == 0 and resumed.returncode == 0 and ": applied revision=" in resumed.stderr
              and resumed.stdout.startswith("no_change revision="), (restart, resumed))
        # A lost state file meets session_fenced: exit 1 naming the remedy.
        shutil.rmtree(case.state / "producer")
        lost = case.run("set", "svc:lost", '{"default":1}')
        check("a removed S/producer exits 1 naming the remedy",
              lost.returncode == 1 and "session_fenced" in lost.stderr and "a new producer name" in lost.stderr, lost)
    finally:
        case.close()


def no_credential() -> None:
    """No credential: exit 1 naming the three sources, no filesystem error, nothing written."""
    case = Case("no-credential")
    try:
        unset = case.run("set", "svc:k", '{"default":1}', env={"HOME": None})
        want = f"detent: no producer credential: none in the state directory's founded/producer.json, {SOURCES}\n"
        check("HOME unset: exit 1 naming the three sources", (unset.returncode, unset.stderr) == (1, want), unset)
        case.state.mkdir(parents=True)
        case.state.chmod(0o000)
        before = snapshot(case.home)
        closed = case.run("set", "svc:k", '{"default":1}')
        want = f"detent: no producer credential: none in {case.founded}/producer.json, {SOURCES}\n"
        check("S at 0000: exit 1 naming the three sources, nothing written",
              (closed.returncode, closed.stderr) == (1, want) and snapshot(case.home) == before, closed)
        missing = case.run("set", "svc:k", '{"default":1}', env={"DETENT_PRODUCER_CONFIG": str(case.root / "absent.json")})
        check("a named credential that is absent exits 1 naming it",
              missing.returncode == 1 and "absent.json" in missing.stderr and snapshot(case.home) == before, missing)
    finally:
        case.close()


def planted_state() -> None:
    """R2 at D5's creation: an S planted between the door's read and its provisioning call is refused."""
    case = Case("planted")
    try:
        case.found()
        credential = case.root / "producer.json"
        shutil.copy(case.founded / "producer.json", credential)
        credential.chmod(0o600)
        source = json.loads(credential.read_text())
        source["ca"] = str(case.founded / "tls" / "ca.pem")
        credential.write_text(json.dumps(source))
        sticky = case.root / "sticky"
        sticky.mkdir()
        sticky.chmod(0o1777)
        hold = case.root / "hold"
        environment = case.env | {"XDG_STATE_HOME": str(sticky), "DETENT_PRODUCER_CONFIG": str(credential),
                                  "DETENT_SET_HOLD_AT": "door", "DETENT_SET_HOLD_FILE": str(hold)}
        held = subprocess.Popen([str(twin), "set", "svc:k", '{"default":1}'], env=environment,
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        deadline = time.monotonic() + 60
        while not Path(f"{hold}.held").exists() and time.monotonic() < deadline and held.poll() is None:
            time.sleep(0.02)
        planted = sticky / "detent"
        planted.mkdir()
        planted.chmod(0o777)
        before = snapshot(planted)
        hold.touch()
        out, err = held.communicate(timeout=60)
        want = f"detent: state directory {planted} is not the caller's own: group- or other-writable (mode 0777)\n"
        check("planted S at D5's creation: exit 1 naming S, S entry for entry as before",
              (held.returncode, err) == (1, want) and snapshot(planted) == before, (held.returncode, out, err))
        named = case.run("set", "svc:k", '{"default":1}', env={"DETENT_PRODUCER_CONFIG": str(credential)})
        check("a named credential publishes, its state beneath the user S",
              named.returncode == 0 and (case.state / "producer" / str(source["cluster"])).is_file(), named)
        # producer_path in detent-agent.json, relative to the file; DETENT_PRODUCER_CONFIG over it.
        config = case.root / "agent.json"
        config.write_text(json.dumps({"producer_path": credential.name}))
        config.chmod(0o600)
        keyed = case.run("set", "svc:keyed", '{"default":3}', "--config", str(config))
        check("producer_path in detent-agent.json, relative to it, publishes",
              (keyed.returncode, keyed.stdout) == (0, "applied revision=2\n"), keyed)
        over = case.run("set", "svc:keyed", '{"default":4}', "--config", str(config),
                        env={"DETENT_PRODUCER_CONFIG": str(case.root / "absent.json")})
        check("DETENT_PRODUCER_CONFIG over producer_path", over.returncode == 1 and "absent.json" in over.stderr, over)
    finally:
        case.close()


def main() -> int:
    global detent, authority, twin, scratch
    detent, authority, twin = (Path(a).resolve() for a in sys.argv[1:4])
    for program in (detent, authority, twin):
        if not program.exists():
            print(f"setup: {program} is missing")
            return 2
    Path(".scratch").mkdir(exist_ok=True)
    scratch = Path(tempfile.mkdtemp(prefix="set.", dir=".scratch")).resolve()
    try:
        for test in (set_then_get, kill_retry, no_credential, planted_state):
            test()
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
