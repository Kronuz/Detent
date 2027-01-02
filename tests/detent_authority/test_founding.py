"""Founding an authority of one by directory state (design quickstart-zero-config.md, C3b's checks).

Runs the installed-shape binary and its stop-hooked twin with a fresh HOME per case and prints one
PASS or FAIL line per check. Usage: test_founding.py DETENT_AUTHORITY STOP_HOOKED [CHECK...]
"""

from __future__ import annotations

import errno
import fcntl
import http.client
import json
import os
import re
import resource
import shutil
import signal
import ssl
import stat
import subprocess
import sys
import time
from collections.abc import Callable
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
from ports import lease_ports, release_ports  # noqa: E402

EX_USAGE, EX_CONFIG = 64, 78
FOUNDED = {"detent-authority.json", "authority-secrets.json", "managed.json", "producer.json", "tls"}
TLS = {"ca.key", "node.key", "ca.pem", "node.pem"}
# Founding's writes, each a phase of the stop-hooked twin (src/detent_authority/founding.cc).
WRITES = [
    "founding-staging",
    "founding-locked",
    "founding-emptied",
    "founding-tls",
    "founding-identity",
    "founding-configuration",
    "founding-renamed",
    "founding-synced",
]
APPLE = sys.platform == "darwin"
binary = Path()
hooked = Path()
scratch = Path()
failures: list[str] = []


def snapshot(root: Path, skip: tuple[str, ...] = ()) -> dict[str, tuple[Any, ...]]:
    """Every entry beneath `root` but `skip`'s top-level names, never walked (a live authority's state):
    by relative path, its type, mode and bytes or link target."""
    entries: dict[str, tuple[Any, ...]] = {}
    if not os.path.lexists(root):
        return entries
    paths: list[Path] = []
    for directory, dirs, files in os.walk(root):
        if Path(directory) == root:
            dirs[:] = [name for name in dirs if name not in skip]
            files = [name for name in files if name not in skip]
        paths += [Path(directory) / name for name in [*dirs, *files]]
    for path in [root, *sorted(paths)]:
        status = path.lstat()
        name = str(path.relative_to(root))
        mode = stat.S_IMODE(status.st_mode)
        if stat.S_ISLNK(status.st_mode):
            entries[name] = ("link", os.readlink(path))
        elif stat.S_ISDIR(status.st_mode):
            entries[name] = ("dir", mode)
        else:
            entries[name] = ("file", mode, path.read_bytes())
    return entries


class Case:
    """One host: a fresh HOME, its own port and runtime directory, no XDG variable."""

    def __init__(self, name: str, umask: int = 0o022) -> None:
        self.name = name
        self.root = scratch / name
        self.home = self.root / "home"
        self.home.mkdir(parents=True, mode=0o700)
        self.runtime = self.root / "run"
        self.port = lease_ports(1)[0]
        self.umask = umask
        self.env = {k: v for k, v in os.environ.items() if not k.startswith(("XDG_", "DETENT_"))}
        self.env["HOME"] = str(self.home)
        if APPLE:
            self.config = self.home / "Library" / "Application Support" / "Detent"
            self.state = self.config / "state"
        else:
            self.config = self.home / ".config" / "detent"
            self.state = self.home / ".local" / "state" / "detent"
        self.founded = self.state / "founded"
        self.pids: list[int] = []

    def run(
        self,
        *args: str,
        program: Path | None = None,
        env: dict[str, str] | None = None,
        wait: bool = True,
        preexec: Callable[[], None] | None = None,
    ) -> subprocess.CompletedProcess[str] | subprocess.Popen[str]:
        command = [str(program or binary), *args]
        environment = self.env | (env or {})
        old = os.umask(self.umask)
        try:
            if not wait:
                return subprocess.Popen(
                    command, env=environment, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                    preexec_fn=preexec, restore_signals=preexec is None,
                )
            return subprocess.run(command, env=environment, capture_output=True, text=True, timeout=120)
        finally:
            os.umask(old)

    def start_args(self, port: int | None = None) -> list[str]:
        return ["--daemonize", "--port", str(port or self.port), "--runtime-dir", str(self.runtime)]

    def start(self, **kwargs: Any) -> subprocess.CompletedProcess[str]:
        result = self.run(*self.start_args(), **kwargs)
        assert isinstance(result, subprocess.CompletedProcess)
        if result.returncode == 0:
            self.remember(self.port)
        return result

    def remember(self, port: int) -> None:
        pid_file = self.runtime / f"detent-authority-{port}.pid"
        if pid_file.exists():
            text = pid_file.read_text().strip()
            if text.isdigit():
                self.pids.append(int(text))

    def stop(self) -> None:
        for pid in self.pids:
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
        self.pids.clear()

    def close(self) -> None:
        self.stop()
        release_ports([self.port])
        for path in [self.root, *self.root.rglob("*")]:
            if path.is_dir() and not path.is_symlink():
                path.chmod(0o700)
        shutil.rmtree(self.root, ignore_errors=True)

    def request(self, token: str, port: int | None = None) -> int:
        """The status of an `open` with `token`, verified against the founded CA and `localhost`."""
        main = json.loads((self.founded / "detent-authority.json").read_text())
        context = ssl.create_default_context(cafile=str(self.founded / "tls" / "ca.pem"))
        connection = http.client.HTTPSConnection("localhost", port or self.port, context=context, timeout=10)
        body = json.dumps(
            {
                "cluster": main["cluster"],
                "group": main["group"],
                "epoch": main["epoch"],
                "expected_generation": 0,
                "nonce": "00000000000000000000000000000001",
            }
        )
        try:
            connection.request(
                "POST", "/open", body, {"Authorization": f"Bearer {token}", "Content-Type": "application/json"}
            )
            return connection.getresponse().status
        finally:
            connection.close()


def check(name: str, condition: bool, detail: object = "") -> None:
    if condition:
        print(f"PASS {name}")
    else:
        failures.append(name)
        print(f"FAIL {name}: {detail}")


def founded_line(stderr: str) -> str | None:
    match = re.search(r"founded authority ([0-9a-f]{32}) in (.+)", stderr)
    return match.group(0) if match else None


def founded_whole(case: Case, label: str) -> None:
    """S/founded holds exactly the founded names, no S/.founding, every mode as File Permissions."""
    names = {p.name for p in case.founded.iterdir()} if case.founded.is_dir() else set()
    check(f"{label}: S/founded holds exactly the founded names", names == FOUNDED, sorted(names))
    tls = {p.name for p in (case.founded / "tls").iterdir()} if (case.founded / "tls").is_dir() else set()
    check(f"{label}: S/founded/tls holds exactly the identity", tls == TLS, sorted(tls))
    check(f"{label}: no S/.founding", not os.path.lexists(case.state / ".founding"))
    modes = {
        str(p.relative_to(case.state)): stat.S_IMODE(p.lstat().st_mode)
        for p in [case.state, case.founded, *case.founded.rglob("*")]
    }
    wrong = {
        name: oct(mode)
        for name, mode in modes.items()
        if mode != (0o700 if (case.state / name).is_dir() else 0o600)
    }
    check(f"{label}: every mode by stat (directories 0700, files 0600)", not wrong, wrong)


def tokens(case: Case) -> tuple[str, str]:
    producer = json.loads((case.founded / "producer.json").read_text())["token"]
    agent = json.loads((case.founded / "managed.json").read_text())["token"]
    return producer, agent


def not_after(path: Path) -> str:
    return subprocess.run(
        ["openssl", "x509", "-noout", "-enddate", "-in", str(path)], capture_output=True, text=True, check=True
    ).stdout.strip()


def check_fresh() -> None:
    """A fresh HOME founds, serves both tokens, and a second start runs from S/founded."""
    case = Case("fresh")
    try:
        result = case.start()
        check("fresh: the start founds and runs", result.returncode == 0, (result.returncode, result.stderr))
        line = founded_line(result.stderr)
        check("fresh: it warns `founded authority <cluster> in S/founded`",
              line is not None and line.endswith(str(case.founded)), result.stderr)
        founded_whole(case, "fresh")
        main = json.loads((case.founded / "detent-authority.json").read_text())
        check("fresh: the main file names the store S/authority, absolute",
              main.get("directory") == str(case.state / "authority"), main)
        producer, agent = tokens(case)
        check("fresh: the producer token opens a session", case.request(producer) == 200)
        check("fresh: the agent token is a credential without publish (403)", case.request(agent) == 403)
        check("fresh: an unknown token is refused (401)", case.request("0" * 64) == 401)
        check("fresh: the leaf's notAfter is the CA's",
              not_after(case.founded / "tls" / "node.pem").split("=")[1]
              == not_after(case.founded / "tls" / "ca.pem").split("=")[1])
        if APPLE:
            created = {str(p.relative_to(case.home)) for p in case.home.rglob("*")}
            outside = {p for p in created if not p.startswith(str(case.state.relative_to(case.home)))}
            check("fresh: only C and C/state are created outside S (macOS)",
                  outside == {"Library", "Library/Application Support", "Library/Application Support/Detent"},
                  sorted(outside))
            check("fresh: C holds only state", {p.name for p in case.config.iterdir()} == {"state"})
        else:
            check("fresh: no C created (Linux)", not os.path.lexists(case.config))
        status = case.run("--status", "--port", str(case.port), "--runtime-dir", str(case.runtime))
        check("fresh: --status finds the founded authority", status.returncode == 0 and "running (pid" in status.stdout,
              (status.returncode, status.stdout, status.stderr))
        before = snapshot(case.founded)
        case.stop()
        again = case.start()
        check("fresh: a second start runs from S/founded", again.returncode == 0 and founded_line(again.stderr) is None,
              (again.returncode, again.stderr))
        check("fresh: S/founded unchanged by the second start", snapshot(case.founded) == before)
        check("fresh: the second start serves the same tokens", case.request(producer) == 200)
    finally:
        case.close()


def check_umask() -> None:
    """A start under umask 0277 founds with every mode as under 0022."""
    case = Case("umask", umask=0o277)
    try:
        case.runtime.mkdir(mode=0o700)  # the runtime directory is release 1's, outside founding
        result = case.start()
        check("umask 0277: the start founds", result.returncode == 0, (result.returncode, result.stderr))
        founded_whole(case, "umask 0277")
    finally:
        case.close()


def check_status_never_founds() -> None:
    case = Case("status")
    try:
        result = case.run("--status", "--port", str(case.port), "--runtime-dir", str(case.runtime))
        assert isinstance(result, subprocess.CompletedProcess)
        check("--status never founds: release 1's answer", result.returncode == 1 and "not reachable" in result.stdout,
              (result.returncode, result.stdout))
        check("--status never founds: nothing created in HOME", not any(case.home.iterdir()))
        explicit = case.run("--config", str(case.root / "absent.json"), *case.start_args())
        check("an explicit absent --config stays refused: release 1's exit 1, nothing created in HOME",
              explicit.returncode == 1 and "cannot open private configuration" in explicit.stderr and not any(case.home.iterdir()), (explicit.returncode, explicit.stderr))
    finally:
        case.close()


def wait_for(path: Path, seconds: float = 60) -> bool:
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        if path.exists():
            return True
        time.sleep(0.02)
    return False


def held(
    case: Case, phase: str, name: str, preexec: Callable[[], None] | None = None, env: dict[str, str] | None = None
) -> tuple[subprocess.Popen[str], Path]:
    hold = case.root / f"hold-{name}"
    process = case.run(*case.start_args(), program=hooked, wait=False, preexec=preexec,
                       env={"DETENT_AUTHORITY_HOLD_AT": phase, "DETENT_AUTHORITY_HOLD_FILE": str(hold)} | (env or {}))
    assert isinstance(process, subprocess.Popen)
    return process, hold


def reached(hold: Path, seconds: float = 60) -> bool:
    return wait_for(Path(f"{hold}.reached"), seconds)


def locked(path: Path) -> bool:
    """Whether another process holds `path`'s flock: a probe that never waits and keeps nothing."""
    descriptor = os.open(path, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW)
    try:
        fcntl.flock(descriptor, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        return True
    finally:
        os.close(descriptor)
    return False


def no_writes() -> None:
    """A child whose regular-file writes fail with EFBIG: founding fails at its first publish."""
    signal.signal(signal.SIGPIPE, signal.SIG_DFL)
    signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
    resource.setrlimit(resource.RLIMIT_FSIZE, (1, 1))


def finish(process: subprocess.Popen[str]) -> tuple[int | None, str]:
    """The exit and stderr of `process`, killed when it runs past 60 s (None)."""
    try:
        _, err = process.communicate(timeout=60)
        return process.returncode, err
    except subprocess.TimeoutExpired:
        process.kill()
        _, err = process.communicate()
        return None, err


def check_two_starts() -> None:
    """Two starts held between the table read and the lock found once."""
    case = Case("two-starts")
    try:
        first, first_hold = held(case, "founding-read", "first")
        second, second_hold = held(case, "founding-read", "second")
        reached = wait_for(Path(f"{first_hold}.reached")) and wait_for(Path(f"{second_hold}.reached"))
        check("two starts: both held after the table read", reached)
        first_hold.touch()
        second_hold.touch()
        outs = [p.communicate(timeout=120) for p in (first, second)]
        codes = [first.returncode, second.returncode]
        case.remember(case.port)
        lines = [founded_line(err) for _, err in outs]
        check("two starts: both exit 0", codes == [0, 0], (codes, outs))
        check("two starts: exactly one founds", sum(line is not None for line in lines) == 1, lines)
        founded_whole(case, "two starts")
        producer, agent = tokens(case)
        secrets = json.loads((case.founded / "authority-secrets.json").read_text())["credentials"]
        check("two starts: every client token is the served authority's",
              {c["token"] for c in secrets} == {producer, agent} and case.request(producer) == 200
              and case.request(agent) == 403)
    finally:
        case.close()


def check_kills() -> None:
    """A kill at each write, then a restart, runs with no S/.founding."""
    for phase in WRITES:
        case = Case(f"kill-{phase}")
        try:
            killed = case.run(*case.start_args(), program=hooked,
                              env={"DETENT_AUTHORITY_STOP_AT": phase, "DETENT_AUTHORITY_STOP_SIGNAL": "KILL"})
            check(f"kill at {phase}: killed there", killed.returncode == -signal.SIGKILL,
                  (killed.returncode, killed.stderr))
            restart = case.start()
            check(f"kill at {phase}: the restart runs", restart.returncode == 0, (restart.returncode, restart.stderr))
            founded_whole(case, f"kill at {phase}")
            renamed = WRITES.index(phase) >= WRITES.index("founding-renamed")
            check(f"kill at {phase}: the restart {'runs from' if renamed else 'founds'} S/founded",
                  (founded_line(restart.stderr) is None) == renamed, restart.stderr)
            producer, _ = tokens(case)
            check(f"kill at {phase}: the restart serves the founded token", case.request(producer) == 200)
        finally:
            case.close()


def check_leftover() -> None:
    case = Case("leftover")
    try:
        staging = case.state / ".founding"
        (staging / "tls").mkdir(parents=True, mode=0o700)
        case.state.chmod(0o700)
        (staging / "stray").write_text("stray")
        (staging / "tls" / "node.key.new").write_text("-----BEGIN")
        (staging / "managed.json.new").write_text("{")
        result = case.start()
        check("leftover: the start empties S/.founding and founds", result.returncode == 0, (result.returncode, result.stderr))
        founded_whole(case, "leftover")
    finally:
        case.close()


def check_configuration_untouched() -> None:
    """Founding writes nothing in C: each client file and .new name there stays byte for byte."""
    case = Case("c-untouched")
    try:
        case.config.mkdir(parents=True, mode=0o700)
        if APPLE:
            case.state.mkdir(mode=0o700)
        names = ["managed.json", "producer.json", "authority-secrets.json", "detent-agent.json", "detent-relay.json",
                 "authority-secrets.json.new", "managed.json.new", "producer.json.new", "detent-authority.json.new"]
        for index, name in enumerate(names):
            (case.config / name).write_bytes(os.urandom(64 + index))
            (case.config / name).chmod(0o600)
        before = snapshot(case.config, skip=("state",))  # on macOS S is C/state, the authority's live state
        result = case.start()
        check("C's files: the start founds", result.returncode == 0, (result.returncode, result.stderr))
        after = snapshot(case.config, skip=("state",))
        check("C's files: C entry for entry and byte for byte as before", after == before)
        founded_whole(case, "C's files")
    finally:
        case.close()
    case = Case("c-read-only")
    try:
        case.config.mkdir(parents=True, mode=0o700)
        if APPLE:
            case.state.mkdir(mode=0o700)
        case.config.chmod(0o555)
        result = case.start()
        check("a read-only C (0555) founds", result.returncode == 0, (result.returncode, result.stderr))
        check("a read-only C stays 0555", stat.S_IMODE(case.config.stat().st_mode) == 0o555)
    finally:
        case.close()


def refused(case: Case, label: str, names: str, reason: str, prepare: Callable[[], None]) -> None:
    prepare()
    before = snapshot(case.state)
    result = case.start()
    check(f"{label}: exits EX_CONFIG naming {names}: {reason}",
          result.returncode == EX_CONFIG and f"{names}: {reason}" in result.stderr
          if reason != "lost" else result.returncode == EX_CONFIG and f"{names} holds an authority's state" in result.stderr,
          (result.returncode, result.stderr))
    check(f"{label}: S byte-identical, no S/.founding", snapshot(case.state) == before)


def check_refusals() -> None:
    def state(case: Case) -> None:
        case.state.mkdir(parents=True, mode=0o700)
        case.state.chmod(0o700)

    rows: list[tuple[str, Callable[[Case], str], str, Callable[[Case], None]]] = [
        ("S/founded a file", lambda c: str(c.founded), "not a directory",
         lambda c: (state(c), c.founded.write_text("x"), c.founded.chmod(0o600))),
        ("S/founded a dangling link", lambda c: str(c.founded), "a symbolic link",
         lambda c: (state(c), c.founded.symlink_to(c.root / "nowhere"))),
        ("S/founded holding an operator file", lambda c: str(c.founded / "notes.txt"), "an entry with no detent-authority.json beside it",
         lambda c: (state(c), c.founded.mkdir(mode=0o700), (c.founded / "notes.txt").write_text("mine"))),
        ("a lost configuration in S/authority", lambda c: str(c.state / "authority"), "lost",
         lambda c: (state(c), (c.state / "authority").mkdir(mode=0o700), (c.state / "authority" / "journal").write_text("j"))),
        ("only S/authority.history holding files", lambda c: str(c.state / "authority.history"), "lost",
         lambda c: (state(c), (c.state / "authority.history").mkdir(mode=0o700),
                    (c.state / "authority.history" / "h").write_text("h"))),
        ("S/founded's main file a link", lambda c: str(c.founded / "detent-authority.json"), "a symbolic link",
         lambda c: (state(c), c.founded.mkdir(mode=0o700), (c.state / "main.json").write_text("{}"),
                    (c.founded / "detent-authority.json").symlink_to(c.state / "main.json"))),
        # S/.founding planted, or a leftover founding never makes: the start never held its lock, so it
        # changes nothing there.
        ("S/.founding a link", lambda c: str(c.state / ".founding"), "open journal directory",
         lambda c: (state(c), (c.state / "elsewhere").mkdir(mode=0o700), (c.state / "elsewhere" / "kept").write_text("k"),
                    (c.state / ".founding").symlink_to(c.state / "elsewhere"))),
        ("S/.founding a file", lambda c: str(c.state / ".founding"), "open journal directory",
         lambda c: (state(c), (c.state / ".founding").write_text("x"))),
        ("S/.founding group- and other-writable", lambda c: str(c.state / ".founding"),
         "journal directory requires exclusive ownership",
         lambda c: (state(c), (c.state / ".founding").mkdir(), (c.state / ".founding").chmod(0o777),
                    (c.state / ".founding" / "kept").write_text("k"))),
    ]
    for label, name, reason, prepare in rows:
        case = Case(re.sub(r"[^a-z]+", "-", label.lower()))
        try:
            refused(case, label, name(case), reason, lambda: prepare(case))
        finally:
            case.close()
    case = Case("empty-founded")
    try:
        state(case)
        case.founded.mkdir(mode=0o700)
        result = case.start()
        check("an empty S/founded founds", result.returncode == 0, (result.returncode, result.stderr))
        founded_whole(case, "an empty S/founded")
    finally:
        case.close()
    case = Case("agent-producer")
    try:
        state(case)
        for name in ("agent", "producer"):
            (case.state / name).mkdir(mode=0o700)
            (case.state / name / "kept").write_text(name)
        live = ("authority.history", "authority", "founded", ".founding")  # the founded authority's own
        before = snapshot(case.state, skip=live)
        result = case.start()
        check("S/agent and S/producer alone do not block", result.returncode == 0, (result.returncode, result.stderr))
        after = snapshot(case.state, skip=live)
        check("S/agent and S/producer untouched", after == before)
    finally:
        case.close()


def check_read_order() -> None:
    """N17: a start held after parse's lookup, or between the stores read and the lookup, while a
    first start founds and serves, then released, does not refuse: it runs from S/founded."""
    for phase in ("parsed", "founding-stores"):
        case = Case(f"read-order-{phase}")
        try:
            case.state.mkdir(parents=True, mode=0o700)  # an own S, so the late start reads its stores first
            case.state.chmod(0o700)
            late, hold = held(case, phase, "late")
            check(f"read order ({phase}): the late start held", wait_for(Path(f"{hold}.reached")))
            first = case.start()
            check(f"read order ({phase}): the first start founds and serves",
                  first.returncode == 0 and founded_line(first.stderr) is not None, (first.returncode, first.stderr))
            hold.touch()
            _, err = late.communicate(timeout=120)
            check(f"read order ({phase}): the late start runs from S/founded",
                  late.returncode == 0 and founded_line(err) is None, (late.returncode, err))
        finally:
            case.close()


def check_planted() -> None:
    """R2 on the provisioning call's descriptor: an S made group- and other-writable while a start is
    held between the table read and the door's provisioning call is refused naming S, nothing written.
    The container half plants another login user's S (test_founding_container.sh)."""
    case = Case("planted")
    try:
        if APPLE:
            case.config.mkdir(parents=True, mode=0o700)
        # A start that wrote S/.founding in the planted S would be killed there: the refusal must come
        # from the provisioning call, not from the lookup's read under the lock.
        late, hold = held(case, "founding-read", "planted",
                          env={"DETENT_AUTHORITY_STOP_AT": "founding-staging", "DETENT_AUTHORITY_STOP_SIGNAL": "KILL"})
        check("planted S: the start held before provisioning", wait_for(Path(f"{hold}.reached")))
        case.state.mkdir(parents=True)
        case.state.chmod(0o777)
        before = snapshot(case.state)
        hold.touch()
        _, err = late.communicate(timeout=120)
        check("planted S: exits EX_CONFIG naming S and the reason",
              late.returncode == EX_CONFIG and str(case.state) in err and "other-writable" in err, (late.returncode, err))
        check("planted S: S entry for entry as before", snapshot(case.state) == before)
    finally:
        case.close()


def check_copy_in_c_wins() -> None:
    """A main file copied into C with absolute names wins over S/founded's."""
    case = Case("copy-in-c")
    try:
        first = case.start()
        check("copy in C: founded", first.returncode == 0, first.stderr)
        case.stop()
        main = json.loads((case.founded / "detent-authority.json").read_text())
        tls = main["publisher_tls"]
        for key in tls:
            tls[key] = str(case.founded / tls[key])
        main["secrets"] = str(case.founded / main["secrets"])
        other = lease_ports(1)[0]
        main["port"] = other
        case.config.mkdir(parents=True, exist_ok=True, mode=0o700)
        copy = case.config / "detent-authority.json"
        copy.write_text(json.dumps(main))
        copy.chmod(0o600)
        result = case.run("--daemonize", "--runtime-dir", str(case.runtime))
        case.remember(other)
        check("copy in C: the start runs from C's copy (its port)", result.returncode == 0 and case.request(
            tokens(case)[0], other) == 200, (result.returncode, result.stderr))
        release_ports([other])
    finally:
        case.close()


def check_expiry_warning() -> None:
    """A configuration whose certificate expires within 14 days logs the warning."""
    case = Case("expiry")
    try:
        first = case.start()
        check("expiry: founded", first.returncode == 0, first.stderr)
        case.stop()
        log_path = case.runtime / f"detent-authority-{case.port}.log"
        fresh = log_path.read_text(errors="replace")
        check("expiry: a fresh founding logs no expiry warning", "expires in" not in fresh, fresh[-400:])
        tls = case.founded / "tls"
        subprocess.run(["openssl", "req", "-x509", "-new", "-key", str(tls / "node.key"), "-days", "7",
                        "-subj", "/CN=localhost", "-addext", "subjectAltName=DNS:localhost,IP:127.0.0.1",
                        "-out", str(tls / "node.pem")], check=True, capture_output=True)
        (tls / "node.pem").chmod(0o600)
        result = case.start()
        log = log_path.read_text(errors="replace")[len(fresh):]
        check("expiry: a certificate within 14 days logs the warning",
              result.returncode == 0 and re.search(r"certificate .*node\.pem expires in [67] days", log) is not None,
              (result.returncode, result.stderr, log[-400:]))
        case.stop()
    finally:
        case.close()


def check_rename_semantics() -> None:
    """rename(2) of a flocked directory onto an empty one moves the lock; onto a non-empty one fails."""
    root = scratch / "rename"
    root.mkdir()
    try:
        staging, target, full = root / ".founding", root / "founded", root / "full"
        staging.mkdir()
        target.mkdir()
        full.mkdir()
        (full / "kept").write_text("kept")
        descriptor = os.open(staging, os.O_RDONLY)
        fcntl.flock(descriptor, fcntl.LOCK_EX | fcntl.LOCK_NB)
        os.rename(staging, target)
        other = os.open(target, os.O_RDONLY)
        try:
            fcntl.flock(other, fcntl.LOCK_EX | fcntl.LOCK_NB)
            moved = False
        except BlockingIOError:
            moved = True
        check("rename onto an empty directory: done, the flock moves with the inode", moved and not staging.exists())
        os.mkdir(staging)
        try:
            os.rename(staging, full)
            code = 0
        except OSError as error:
            code = error.errno
        check("rename onto a non-empty directory: ENOTEMPTY, the target unchanged",
              code in (errno.ENOTEMPTY, errno.EEXIST) and (full / "kept").read_text() == "kept", code)
        os.close(other)
        os.close(descriptor)
    finally:
        shutil.rmtree(root, ignore_errors=True)


def check_lock() -> None:
    """Step 3's flock: a start held at founding-locked holds S/.founding's lock, and a second start
    waits on it until the first has founded, then runs from S/founded."""
    case = Case("lock")
    try:
        first, first_hold = held(case, "founding-locked", "first")
        check("lock: the first start held at founding-locked", reached(first_hold))
        staging = case.state / ".founding"
        check("lock: S/.founding's flock is held there", locked(staging))
        second, second_hold = held(case, "founding-locked", "second")
        time.sleep(2)
        check("lock: the second start does not pass the lock while the first holds it", not reached(second_hold, 0))
        first_hold.touch()
        code, err = finish(first)
        check("lock: the first start founds", code == 0 and founded_line(err) is not None, (code, err))
        case.remember(case.port)
        check("lock: the second start passes the lock after", reached(second_hold))
        check("lock: on its own S/.founding, locked", staging.is_dir() and locked(staging))
        second_hold.touch()
        code, err = finish(second)
        check("lock: the second start runs from S/founded", code == 0 and founded_line(err) is None, (code, err))
        founded_whole(case, "lock")
    finally:
        case.close()


def check_failed_cleanup() -> None:
    """Step 8's failure (review F1): a start that fails after S/.founding exists removes it and syncs
    S before it releases the lock, so a second start never takes the lock on the inode being removed."""
    case = Case("failed-cleanup")
    try:
        first, first_hold = held(case, "founding-failed", "first", preexec=no_writes)
        check("failed cleanup: the first start fails at its first write, held there", reached(first_hold))
        staging = case.state / ".founding"
        check("failed cleanup: S/.founding's flock is still held between the failure and the removal",
              staging.is_dir() and locked(staging))
        second, second_hold = held(case, "founding-locked", "second")
        time.sleep(2)
        check("failed cleanup: the second start does not reach founding-locked meanwhile", not reached(second_hold, 0))
        first_hold.touch()
        code, err = finish(first)
        check("failed cleanup: the first start exits EX_CONFIG naming S/.founding",
              code == EX_CONFIG and f"cannot found an authority in {staging}: " in err, (code, err))
        check("failed cleanup: the second start reaches founding-locked after", reached(second_hold))
        check("failed cleanup: on its own S/.founding, empty and locked",
              staging.is_dir() and not any(staging.iterdir()) and locked(staging))
        second_hold.touch()
        code, err = finish(second)
        case.remember(case.port)
        check("failed cleanup: the second start founds", code == 0 and founded_line(err) is not None, (code, err))
        founded_whole(case, "failed cleanup")
    finally:
        case.close()


def check_recheck() -> None:
    """Step 3's inode recheck: a start that opened S/.founding and waits on its lock while the holder
    refuses and removes it locks a fresh S/.founding, and founds."""
    case = Case("recheck")
    try:
        case.state.mkdir(parents=True, mode=0o700)
        case.state.chmod(0o700)
        first, first_hold = held(case, "founding-locked", "first")
        check("recheck: the first start holds the lock", reached(first_hold))
        second, second_hold = held(case, "founding-opened", "second")
        check("recheck: the second start opened the same S/.founding", reached(second_hold))
        store = case.state / "authority"
        store.mkdir(mode=0o700)
        (store / "journal").write_text("j")
        first_hold.touch()
        code, err = finish(first)
        check("recheck: the first start refuses under the lock, naming S/authority",
              code == EX_CONFIG and f"{store} holds an authority's state" in err, (code, err))
        check("recheck: the refusal removed S/.founding before the lock's release",
              not os.path.lexists(case.state / ".founding"))
        shutil.rmtree(store)
        second_hold.touch()
        code, err = finish(second)
        case.remember(case.port)
        check("recheck: the second start founds on a fresh S/.founding", code == 0 and founded_line(err) is not None,
              (code, err))
        founded_whole(case, "recheck")
    finally:
        case.close()


def check_retargeted() -> None:
    """Review F3: S's path stops reaching the door's descriptor (an ancestor link retargeted, which R2
    leaves out) between the provisioning call and the PosixIO: the start refuses naming S/.founding
    after step 3's tries, writing nothing where the path now leads."""
    case = Case("retargeted")
    try:
        first, second = case.root / "home-a", case.root / "home-b"
        case.home.rename(first)
        second.mkdir(mode=0o700)
        case.home.symlink_to(first.name)
        process, hold = held(case, "founding-staging", "retargeted")
        check("retargeted: the start held after S/.founding's mkdirat", reached(hold))
        relink = case.root / "home.new"
        relink.symlink_to(second.name)
        relink.replace(case.home)
        hold.touch()
        code, err = finish(process)
        check("retargeted: exits EX_CONFIG naming S/.founding, within its tries",
              code == EX_CONFIG and f"cannot found an authority in {case.state / '.founding'}: " in err
              and "tries" in err, (code, err))
        check("retargeted: nothing written where the path leads", not any(second.iterdir()))
    finally:
        case.close()


def check_linked_home() -> None:
    """D282: a HOME that is the caller's own link founds, below the link's target."""
    case = Case("linked-home")
    try:
        target = case.root / "home-a"
        case.home.rename(target)
        case.home.symlink_to(target.name)
        result = case.start()
        check("linked home: founds through the caller's link", result.returncode == 0
              and founded_line(result.stderr) is not None, (result.returncode, result.stderr))
        founded_whole(case, "linked home")
        check("linked home: S is below the link's target", case.state.resolve().is_relative_to(target.resolve()))
    finally:
        case.close()


def check_group_writable() -> None:
    """D282: an ancestor of S group members may write in (umask 002's 0775) is refused, naming it, and
    nothing is created below it."""
    case = Case("group-writable")
    try:
        ancestor = case.home / ("Library" if APPLE else ".local")
        ancestor.mkdir(mode=0o775)
        ancestor.chmod(0o775)
        before = snapshot(ancestor)
        result = case.start()
        check("group-writable: exits EX_CONFIG naming the 0775 ancestor",
              result.returncode == EX_CONFIG
              and f"state directory {case.state}: managed directory component {ancestor.resolve()} "
              "is group- or other-writable (mode 0775)" in result.stderr, (result.returncode, result.stderr))
        check("group-writable: nothing created below it", snapshot(ancestor) == before)
    finally:
        case.close()


def check_acl_deny() -> None:
    """Review F11 (macOS): an own S with `everyone deny delete,add_file`, the door's own S, founds."""
    if not APPLE:
        return
    case = Case("acl-deny")
    try:
        case.state.mkdir(parents=True, mode=0o700)
        case.state.chmod(0o700)
        subprocess.run(["/bin/chmod", "+a", "everyone deny delete,add_file", str(case.state)], check=True)
        result = case.start()
        check("acl deny: an own S with a deny entry founds and runs", result.returncode == 0
              and founded_line(result.stderr) is not None, (result.returncode, result.stderr))
        founded_whole(case, "acl deny")
    finally:
        case.stop()
        subprocess.run(["/bin/chmod", "-N", str(case.state)], check=False)
        case.close()


CHECKS: dict[str, Callable[[], None]] = {
    "fresh": check_fresh,
    "umask": check_umask,
    "status": check_status_never_founds,
    "two-starts": check_two_starts,
    "lock": check_lock,
    "failed-cleanup": check_failed_cleanup,
    "recheck": check_recheck,
    "retargeted": check_retargeted,
    "linked-home": check_linked_home,
    "group-writable": check_group_writable,
    "acl-deny": check_acl_deny,
    "kills": check_kills,
    "leftover": check_leftover,
    "configuration": check_configuration_untouched,
    "refusals": check_refusals,
    "read-order": check_read_order,
    "planted": check_planted,
    "copy-in-c": check_copy_in_c_wins,
    "expiry": check_expiry_warning,
    "rename": check_rename_semantics,
}


def main() -> int:
    global binary, hooked, scratch
    binary, hooked = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    scratch = Path.cwd() / ".scratch" / f"founding-{os.getpid()}"
    scratch.mkdir(parents=True)
    try:
        for name in sys.argv[3:] or CHECKS:
            CHECKS[name]()
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    print(f"{len(failures)} failed" if failures else "all passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
