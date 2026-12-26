"""detent set, the producer command, as one user (design quickstart-zero-config.md C4; D5, R1, R2).

A founded authority of one per case (a fresh HOME, its own port), whose founded producer.json and
managed.json are given that port. detent set runs in the detent-agent beside detent (D252); TWIN is
detent-agent's test-only build, run as `TWIN set ...`, that stops (DETENT_SET_STOP_AT) or holds
(DETENT_SET_HOLD_AT) at a named phase. Root and a second login user are test_set_container.sh's.
Prints one PASS or FAIL line per check; exits 1 on any FAIL.
Usage: test_set.py DETENT DETENT_AUTHORITY TWIN
"""

from __future__ import annotations

import hashlib
import json
import os
import re
import shlex
import shutil
import signal
import socket
import ssl
import stat
import struct
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
from ports import lease_ports, release_ports  # noqa: E402

APPLE = sys.platform == "darwin"
SOURCES = "producer_path in detent-agent.json or DETENT_PRODUCER_CONFIG"
UNLOCATED = f"detent: no producer credential: none in the state directory's founded/producer.json, {SOURCES}\n"
detent = Path()
authority = Path()
twin = Path()
scratch = Path()
roots: list[tuple[str, str]] = []
failures: list[str] = []


def service_account() -> str:
    """The account this platform's packaged detent-agent service runs as: its launchd plist's UserName,
    its rc.d script's detent_agent_user or its systemd unit's User=."""
    packaging = Path(__file__).resolve().parents[2] / "packaging"
    if APPLE:
        found = re.search(
            r"<key>UserName</key>\s*<string>([^<]+)</string>",
            (packaging / "launchd" / "org.detent.detent-agent.plist").read_text(),
        )
    elif sys.platform.startswith("freebsd"):
        found = re.search(r'detent_agent_user:="([^"]+)"', (packaging / "rc.d" / "detent_agent").read_text())
    else:
        found = re.search(r"^User=(\S+)$", (packaging / "systemd" / "detent-agent.service").read_text(), re.M)
    if found is None:
        raise SystemExit("setup: the packaged detent-agent service names no account")
    return found[1]


def message(text: str) -> str:
    """TEXT with each path the run chose (the scratch root, the programs' directories) named by its
    role, so a check reads only the words the program wrote, never a word of the checkout's path."""
    for path, name in roots:
        text = text.replace(path, name)
    return text


def run(argv: list[str], env: dict[str, str], timeout: float) -> subprocess.CompletedProcess[str]:
    """ARGV's exit and its output as message() reads it: every check's one way to run a program."""
    result = subprocess.run(argv, env=env, capture_output=True, text=True, timeout=timeout)
    result.stdout, result.stderr = message(result.stdout), message(result.stderr)
    return result


def finish(process: subprocess.Popen[str], timeout: float) -> tuple[str, str]:
    """A started PROCESS's output as message() reads it, once it exits."""
    out, err = process.communicate(timeout=timeout)
    return message(out), message(err)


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
        return run([str(program or detent), *args], environment, timeout)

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

    def state_file(self) -> Path:
        return self.state / "producer" / str(self.credential()["cluster"])

    def saved(self) -> dict[str, object]:
        return json.loads(self.state_file().read_text())

    def save(self, document: dict[str, object]) -> None:
        """Writes the producer state file as detent set does: private, replaced whole."""
        path = self.state_file()
        path.parent.mkdir(mode=0o700, exist_ok=True)
        staged = path.with_name(path.name + ".edit")
        staged.write_text(json.dumps(document))
        staged.chmod(0o600)
        staged.replace(path)

    def restart(self) -> subprocess.CompletedProcess[str]:
        self.stop()
        return self.run("--daemonize", "--port", str(self.port), "--runtime-dir", str(self.runtime), program=authority)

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
        before = case.run("get", "--runtime-dir", str(case.runtime), "search:max_results")
        check("set then get, its flag before its name, starts the agent and reads 25",
              (before.returncode, before.stdout) == (0, "25\n"), before)
        got = case.run("get", "search:max_results")
        check("set then get reads 25", (got.returncode, got.stdout) == (0, "25\n"), got)
        between = case.run("set", "search:max_results", "--config", str(case.root / "absent.json"), '{"default":25}')
        check("set with a flag between its name and definition reads that flag",
              between.returncode == 1 and message(str(case.root / "absent.json")) in between.stderr, between)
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
        check("HOME unset: exit 1 naming the three sources", (unset.returncode, unset.stderr) == (1, UNLOCATED), unset)
        # --system after the definition; then the command its refusal prints, as printed, NAME and
        # DEFINITION filled in and run as this user rather than through sudo: past argument parsing.
        system = case.run("set", "svc:k", '{"default":1}', "--system")
        account = service_account()
        remedy = system.stderr.rstrip("\n").rpartition("; the system authority's founded credential is its account's: run ")
        words = shlex.split(remedy[2])
        check(f"--system as a login user names the command for the service account, {account}",
              system.returncode == 1 and system.stderr.startswith("detent: no producer credential: none in ")
              and words[:5] == ["sudo", "-u", account, "detent", "set"], system)
        fill = {"NAME": "svc:k", "DEFINITION": '{"default":1}'}
        printed = case.run(*[fill.get(word, word) for word in words[4:]])
        check(f"the printed {shlex.join(words)} runs as printed: the same refusal, not an argument error",
              (printed.returncode, printed.stderr) == (1, system.stderr), printed)
        # The definition's position is the definition, never a flag (N1).
        lone = case.run("set", "svc:k", "--system")
        check("set NAME --system: no definition",
              (lone.returncode, lone.stderr) == (1, "detent: set requires a knob name and a definition\n"), lone)
        valueless = case.run("set", "svc:k", '{"default":1}', "--config", "--system")
        check("--config before another flag: no value",
              (valueless.returncode, valueless.stderr) == (1, "detent: --config requires a value\n"), valueless)
        extra = case.run("set", "svc:k", '{"default":1}', "more")
        check("a third word is refused by name",
              (extra.returncode, extra.stderr) == (1, "detent: unknown argument: more\n"), extra)
        case.state.mkdir(parents=True)
        case.state.chmod(0o000)
        before = snapshot(case.home)
        closed = case.run("set", "svc:k", '{"default":1}')
        want = message(f"detent: no producer credential: none in {case.founded}/producer.json, {SOURCES}\n")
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
        out, err = finish(held, 60)
        want = message(f"detent: state directory {planted} is not the caller's own: group- or other-writable "
                       "(mode 0777)\n")
        check("planted S at D5's creation: exit 1 naming S, S entry for entry as before",
              (held.returncode, err) == (1, want) and snapshot(planted) == before, (held.returncode, out, err))
        named = case.run("set", "svc:k", '{"default":1}', env={"DETENT_PRODUCER_CONFIG": str(credential)})
        check("a named credential publishes, its state beneath the user S",
              named.returncode == 0 and (case.state / "producer" / str(source["cluster"])).is_file(), named)
        # producer_path in detent-agent.json, relative to the file; DETENT_PRODUCER_CONFIG over it.
        config = case.root / "agent.json"
        config.write_text(json.dumps({"producer_path": credential.name}))
        config.chmod(0o600)
        keyed = case.run("set", "--config", str(config), "svc:keyed", '{"default":3}')
        check("producer_path in detent-agent.json, relative to it, publishes, --config first",
              (keyed.returncode, keyed.stdout) == (0, "applied revision=2\n"), keyed)
        over = case.run("set", "svc:keyed", '{"default":4}', "--config", str(config),
                        env={"DETENT_PRODUCER_CONFIG": str(case.root / "absent.json")})
        check("DETENT_PRODUCER_CONFIG over producer_path", over.returncode == 1 and "absent.json" in over.stderr, over)
    finally:
        case.close()


class Endpoint:
    """An HTTPS endpoint with the founded authority's own certificate on a leased port, answering each
    request with the reply set last for its path (or for every path). It gives the answers the founded
    authority does not give on demand (its results, capacity, a reply that is no HTTP) and records the
    paths asked. Its CLOSE: "read" reads the body, answers and closes; "linger" reads only the head,
    answers, half-closes and discards what the client still sends until it closes, as http's
    lingering close after a reply sent before the body was read; "reset" reads only the head, answers
    (or not, with no reply) and closes with SO_LINGER 0."""

    def __init__(self, case: Case) -> None:
        self.port = lease_ports(1)[0]
        self.replies: dict[str, tuple[bytes | None, str]] = {"": (b"", "read")}
        self.asked: list[str] = []
        self.context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        self.context.load_cert_chain(case.founded / "tls" / "node.pem", case.founded / "tls" / "node.key")
        self.listener = socket.create_server(("127.0.0.1", self.port))
        self.listener.settimeout(0.2)
        self.stopped = threading.Event()
        self.thread = threading.Thread(target=self.serve, daemon=True)
        self.thread.start()
        credential = case.credential() | {"port": self.port, "ca": str(case.founded / "tls" / "ca.pem")}
        self.credential = case.root / "endpoint-producer.json"
        self.credential.write_text(json.dumps(credential))
        self.credential.chmod(0o600)

    def answer(self, status: int, reason: str, body: str, close: str = "read", path: str = "") -> None:
        self.raw((f"HTTP/1.1 {status} {reason}\r\nContent-Type: application/json\r\n"
                  f"Content-Length: {len(body)}\r\nConnection: close\r\n\r\n{body}").encode(), close, path)

    def raw(self, reply: bytes | None, close: str = "read", path: str = "") -> None:
        """PATH's reply; "" sets every path's, forgetting each path's own."""
        if not path:
            self.replies.clear()
        self.replies[path] = (reply, close)

    def serve(self) -> None:
        while not self.stopped.is_set():
            try:
                raw, _ = self.listener.accept()
            except OSError:
                continue
            try:
                raw.settimeout(10)
                with self.context.wrap_socket(raw, server_side=True) as connection:
                    data = b""
                    while b"\r\n\r\n" not in data and (chunk := connection.recv(65536)):
                        data += chunk
                    head, _, body = data.partition(b"\r\n\r\n")
                    target = (head.split(b" ") + [b"", b""])[1].decode(errors="replace")
                    self.asked.append(target)
                    reply, close = self.replies.get(target, self.replies[""])
                    length = next((int(line.split(b":", 1)[1]) for line in head.split(b"\r\n")
                                   if line.lower().startswith(b"content-length:")), 0)
                    while close == "read" and len(body) < length and (chunk := connection.recv(65536)):
                        body += chunk
                    if reply:
                        connection.sendall(reply)
                    if close == "linger":
                        connection.shutdown(socket.SHUT_WR)  # drops TLS: what follows is read raw
                        while connection.recv(65536):
                            pass
                    if close == "reset":
                        connection.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0))
            except OSError:
                pass

    def close(self) -> None:
        self.stopped.set()
        self.thread.join()
        self.listener.close()
        release_ports([self.port])


# The state file after a diverged status: the request and the session forgotten (D258).
NO_SESSION = {"generation": 0, "sequence": 0}


def outcomes() -> None:
    """The founded authority's own answers: a diverged status (unknown_session, out_of_order,
    identity_conflict, session_fenced) clears the request and the session."""
    case = Case("outcomes")
    try:
        case.found()
        # A state file whose session the authority never opened: unknown_session.
        case.save({"generation": 1, "sequence": 0})
        unknown = case.run("set", "svc:a", '{"default":1}')
        check("unknown_session exits 1 naming the remedy, the session forgotten",
              unknown.returncode == 1 and "unknown_session" in unknown.stderr and "a new producer name" in unknown.stderr
              and case.saved() == NO_SESSION, (unknown, case.saved()))
        case.state_file().unlink()
        for revision in (1, 2):
            first = case.run("set", "svc:a", f'{{"default":{revision}}}')
            check(f"a new session publishes revision {revision}",
                  (first.returncode, first.stdout) == (0, f"applied revision={revision}\n"), first)
        session = case.saved()
        generation, sequence = session["generation"], session["sequence"]
        check("the session took sequence 2", sequence == 2, session)
        # The founded authority's own answers that leave its high-water mark (2) forget the file's session.
        rows = (
            ("out_of_order", {"generation": generation, "sequence": sequence + 2}),
            ("identity_conflict", {"generation": generation, "sequence": sequence - 1}),
            ("session_fenced", {"generation": generation + 1, "sequence": sequence}),
        )
        for status, planted in rows:
            case.save(planted)
            refused = case.run("set", "svc:a", '{"default":4}')
            check(f"{status} exits 1 naming the remedy, the session forgotten",
                  refused.returncode == 1 and f": {status}: " in refused.stderr and "a new producer name" in refused.stderr
                  and case.saved() == NO_SESSION, (refused, case.saved()))
        # A request in flight answered out_of_order is cleared with the session; the open that follows meets
        # the authority's live session: session_fenced.
        credential = case.credential()
        ahead = sequence + 2
        body = json.dumps({"cluster": credential["cluster"], "group": credential["group"], "epoch": credential["epoch"],
                           "generation": generation, "sequence": ahead + 1, "namespace": "svc",
                           "operations": [{"key": "svc:a", "value": {"default": 5}}]}, separators=(",", ":"))
        case.save({"generation": generation, "sequence": ahead, "request": {"sequence": ahead + 1, "body": body}})
        resent = case.run("set", "svc:a", '{"default":4}')
        check("a request in flight answered out_of_order: cleared with the session, the open session_fenced",
              resent.returncode == 1
              and resent.stderr.startswith(f"detent: the request left in flight (sequence {ahead + 1}): out_of_order: ")
              and "\ndetent: the session open: session_fenced: " in resent.stderr
              and case.saved() == NO_SESSION, (resent, case.saved()))
        case.save(session)
        last = case.run("set", "svc:a", '{"default":4}')
        check("the session's own state publishes the next sequence",
              (last.returncode, last.stdout) == (0, "applied revision=3\n") and case.saved()["sequence"] == sequence + 1,
              (last, case.saved()))
    finally:
        case.close()


# Every answer detent set can receive (producer.cc's table, producer-state.md's Answers): the HTTP
# status, its body, the exit, and the request after it: consumed (cleared, the sequence the request's),
# cleared (the sequence unchanged), forgotten (cleared with the session) or kept (in flight, sent first
# by the next set).
def reply(status: str, **fields: object) -> str:
    return json.dumps({"status": status, "revision": 7, "generation": 1} | fields)


ANSWERS = (
    (200, "OK", reply("applied"), 0, "consumed"),
    (200, "OK", reply("no_change"), 0, "consumed"),
    (409, "Conflict", reply("conflict"), 1, "consumed"),
    (429, "Too Many Requests", reply("capacity"), 1, "consumed"),
    (409, "Conflict", reply("exhausted"), 1, "consumed"),
    (409, "Conflict", reply("unknown_session"), 1, "forgotten"),
    (409, "Conflict", reply("session_fenced"), 1, "forgotten"),
    (409, "Conflict", reply("out_of_order"), 1, "forgotten"),
    (409, "Conflict", reply("result_unavailable"), 1, "forgotten"),
    (409, "Conflict", reply("identity_conflict"), 1, "forgotten"),
    (409, "Conflict", reply("a_status_of_a_later_authority"), 1, "kept"),
    (409, "Conflict", '{"error":"session_busy"}', 75, "kept"),
    (429, "Too Many Requests", '{"error":"producer_busy"}', 75, "kept"),
    (500, "Internal Server Error", "", 75, "kept"),
    (503, "Service Unavailable", '{"error":"outcome_unknown"}', 75, "kept"),
    (200, "OK", '{"revision":7}', 1, "kept"),
    (302, "Found", "", 1, "kept"),
)

# A 4xx without a status refuses only that attempt: each is followed by /result's answer for the
# request's (generation, sequence), which decides the request.
REFUSALS = (
    (400, "Bad Request", '{"error":"invalid_request","detail":"x"}'),
    (401, "Unauthorized", '{"error":"unauthorized"}'),
    (403, "Forbidden", '{"error":"publish_forbidden"}'),
    (404, "Not Found", '{"error":"unknown_endpoint"}'),
    (413, "Payload Too Large", "Payload Too Large\n"),
    (431, "Request Header Fields Too Large", ""),
)
RESULTS = (
    (200, "OK", reply("applied"), 0, "consumed", "a receipt"),
    (409, "Conflict", reply("out_of_order"), 1, "cleared", "out_of_order"),
    (409, "Conflict", reply("session_fenced"), 1, "forgotten", "a diverged status"),
    (404, "Not Found", '{"error":"unknown_endpoint"}', 1, "kept", "a 4xx"),
    (503, "Service Unavailable", '{"error":"outcome_unknown"}', 75, "kept", "a 503"),
)


def answers() -> None:
    """Each answer of the table, from an idle session: its exit and the state file after it; each 4xx
    without a status with each of /result's answers. Then the transport: a reply that is no HTTP, a 413
    at the head followed by the lingering close, and a reset with no answer."""
    case = Case("answers")
    endpoint: Endpoint | None = None
    try:
        case.found()
        first = case.run("set", "svc:a", '{"default":1}')
        check("a new session publishes", (first.returncode, first.stdout) == (0, "applied revision=1\n"), first)
        session = case.saved()
        sequence = session["sequence"]
        endpoint = Endpoint(case)
        elsewhere = {"DETENT_PRODUCER_CONFIG": str(endpoint.credential), "DETENT_SET_DEADLINE_MS": "400"}

        def after(name: str, want_exit: int, want: str, *, program: Path | None = twin,
                  env: dict[str, str] | None = None, key: str = "svc:b",
                  definition: str = '{"default":1}') -> subprocess.CompletedProcess[str]:
            case.save(session)
            result = case.run("set", key, definition, program=program, env=env or elsewhere)
            saved = case.saved()
            request = saved.get("request") or {}
            state = {"consumed": saved == session | {"sequence": sequence + 1},
                     "cleared": saved == session,
                     "forgotten": saved == NO_SESSION,
                     "kept": saved.get("sequence") == sequence and request.get("sequence") == sequence + 1
                     and f'"key":"{key}"' in str(request.get("body"))}
            message = {75: "the outcome is unknown at the deadline", 0: "", 1: ""}[want_exit]
            check(f"{name}: exit {want_exit}, the request {want}",
                  result.returncode == want_exit and state[want] and message in result.stderr
                  and ("it is kept in" in result.stderr) == (want == "kept"),
                  (result, saved))
            return result

        # /result answers a receipt for the rows that never ask it, so asking would consume them.
        for status, reason, body, want_exit, want in ANSWERS:
            endpoint.answer(status, reason, body)
            endpoint.answer(200, "OK", reply("applied"), path="/result")
            endpoint.asked.clear()
            kind = json.loads(body).get("status", "no status") if body.startswith("{") else "no status"
            result = after(f"HTTP {status} {kind}", want_exit, want)
            check(f"HTTP {status} {kind}: /result is not asked", "/result" not in endpoint.asked, endpoint.asked)
        for status, reason, body in REFUSALS:
            for result_status, result_reason, result_body, want_exit, want, kind in RESULTS:
                endpoint.answer(status, reason, body)
                endpoint.answer(result_status, result_reason, result_body, path="/result")
                endpoint.asked.clear()
                name = f"HTTP {status} without a status, then /result's {kind}"
                result = after(name, want_exit, want)
                check(f"{name}: /result asked once after it", endpoint.asked[:2] == ["/transactions", "/result"]
                      and endpoint.asked.count("/transactions") == 1, endpoint.asked)
                if kind == "a receipt":
                    check(f"{name}: the receipt printed", result.stdout == "applied revision=7\n", result)
                if kind == "out_of_order":
                    check(f"{name}: refused, its answer printed", "refused" in result.stderr
                          and f"HTTP {status} " in result.stderr, result)
                if kind == "a 4xx":
                    check(f"{name}: both answers printed", f"HTTP {status} " in result.stderr
                          and "; /result: HTTP 404 " in result.stderr and "refused" not in result.stderr, result)
                if status == 413 and kind == "out_of_order":
                    check("a 413 names request_bytes",
                          "refused (larger than the authority's request_bytes): HTTP 413 Payload Too Large" in result.stderr,
                          result)
        endpoint.raw(b"NOT HTTP\r\n\r\n")
        after("a reply that is no HTTP response", 1, "kept")
        # A 413 at the head, its 200 KB body unread, then the lingering close: read on every platform.
        endpoint.answer(413, "Payload Too Large", "Payload Too Large\n", close="linger")
        endpoint.answer(409, "Conflict", reply("out_of_order"), path="/result")
        endpoint.asked.clear()
        early = after("413 at the head, then a lingering close, then /result's out_of_order", 1, "cleared",
                      key="svc:" + "b" * 100000, definition=json.dumps({"default": "v" * 100000}))
        check("the early 413: /result asked after it, request_bytes named",
              endpoint.asked[:2] == ["/transactions", "/result"]
              and "refused (larger than the authority's request_bytes): HTTP 413 Payload Too Large" in early.stderr,
              (endpoint.asked, early))
        # A reset with no answer, through detent itself (the 30 s deadline): exit 75 passes through the
        # exec, the request kept; the next set against the authority sends it first, applied once.
        endpoint.raw(None, close="reset")
        endpoint.asked.clear()
        after("a reset at the head with no answer, through detent", 75, "kept", program=detent,
              env={"DETENT_PRODUCER_CONFIG": str(endpoint.credential)})
        resumed = case.run("set", "svc:c", '{"default":1}')
        check("the authority then applies the kept request, and the next set publishes",
              resumed.returncode == 0 and resumed.stderr.startswith(f"detent: the request left in flight (sequence "
                                                                    f"{sequence + 1}): applied revision=2")
              and resumed.stdout == "applied revision=3\n" and case.saved() == session | {"sequence": sequence + 2},
              (resumed, case.saved()))
        check("a reset with no answer: /result is not asked", "/result" not in endpoint.asked, endpoint.asked)
    finally:
        if endpoint:
            endpoint.close()
        case.close()


def exchange(case: Case, path: str, fields: dict[str, object], token: str | None = None,
             seconds: float = 20) -> tuple[int, str]:
    """One HTTPS POST to the founded authority as the producer credential: its HTTP status and body.
    Waits out a restart (no connection, 503)."""
    c = case.credential()
    body = json.dumps({"cluster": c["cluster"], "group": c["group"], "epoch": c["epoch"]} | fields).encode()
    host = str(c.get("hostname", "localhost"))
    head = (f"POST {path} HTTP/1.1\r\nHost: {host}\r\nAuthorization: Bearer {token or c['token']}\r\n"
            f"Content-Type: application/json\r\nContent-Length: {len(body)}\r\nConnection: close\r\n\r\n").encode()
    context = ssl.create_default_context(cafile=str(case.founded / "tls" / "ca.pem"))
    deadline = time.monotonic() + seconds
    while True:
        try:
            raw = socket.create_connection((str(c.get("address", "127.0.0.1")), case.port), timeout=10)
            with context.wrap_socket(raw, server_hostname=host) as connection:
                connection.sendall(head + body)
                data = b""
                while chunk := connection.recv(65536):
                    data += chunk
            code = int(data.split(b" ", 2)[1])
            text = data.partition(b"\r\n\r\n")[2].decode(errors="replace")
        except (OSError, IndexError, ValueError) as error:
            code, text = 0, repr(error)
        if code not in (0, 503) or time.monotonic() >= deadline:
            break
        time.sleep(0.2)
    return code, text


def post(case: Case, path: str, fields: dict[str, object], token: str | None = None,
         seconds: float = 20) -> tuple[int, str]:
    """exchange's HTTP status and the body's `status` (or `error`)."""
    code, text = exchange(case, path, fields, token, seconds)
    try:
        document = json.loads(text)
    except ValueError:
        return code, text
    return code, str(document.get("status") or document.get("error") or "")


def strong_read(case: Case, name: str) -> str:
    """NAME as the authority's strong POST /read answers it, "DEFAULT@REVISION" ("absent" when it has no
    such key): `Case.restart` stops the agent too, so `detent get` reads an older generation (N13)."""
    code, text = exchange(case, "/read", {"namespace": name.split(":")[0], "keys": [name]})
    try:
        reply = json.loads(text)
        if name not in reply["knobs"]:
            return "absent"
        return f"{reply['knobs'][name]['default']}@{reply['key_revisions'][name]}"
    except (ValueError, KeyError, TypeError):
        return f"HTTP {code} {text[:160]}"


def digest(body: str) -> str:
    """/result's digest of a request: the SHA-256 of its body."""
    return hashlib.sha256(body.encode()).hexdigest()


def grant(case: Case, **fields: object) -> dict[str, object]:
    """Changes the producer credential's FIELDS in the authority's secrets file and restarts it; returns
    the file as it was, for `restore`."""
    path = case.founded / "authority-secrets.json"
    document = json.loads(path.read_text())
    original = json.loads(json.dumps(document))
    for credential in document["credentials"]:
        if credential.get("producer") == "cli":
            credential.update(fields)
    restore(case, document)
    return original


def restore(case: Case, document: dict[str, object]) -> None:
    case.edit(case.founded / "authority-secrets.json", **document)
    restarted = case.restart()
    if restarted.returncode:
        raise RuntimeError(f"setup: the authority's restart exited {restarted.returncode}: {restarted.stderr}")


def applied_unanswered(case: Case) -> dict[str, object]:
    """Sequence 1 applied; sequence 2 applied at the authority, its answer lost (killed at `answered`)."""
    case.found()
    first = case.run("set", "svc:a", '{"default":1}')
    killed = case.run("set", "svc:a", '{"default":2}', program=twin, env={"DETENT_SET_STOP_AT": "answered"})
    saved = case.saved()
    if first.returncode or killed.returncode != -signal.SIGKILL or saved.get("sequence") != 1 \
            or (saved.get("request") or {}).get("sequence") != 2:
        raise RuntimeError(f"setup: sequence 2 applied and kept: {first}, {killed}, {saved}")
    return saved


def refusals() -> None:
    """A 4xx without a status, from the founded authority or another service of its CA: the request is
    cleared only on /result's status for its sequence, and kept only when /result gives none."""
    # D1: applied, its answer lost, resent with the grants narrowed (400): /result's receipt consumes it.
    case = Case("narrowed")
    try:
        saved = applied_unanswered(case)
        generation = saved["generation"]
        original = grant(case, namespaces=["other"])
        mine = digest(saved["request"]["body"])
        check("/result, the grants narrowed: the applied sequence's receipt for its own digest, another digest's "
              "identity_conflict, the next sequence out_of_order",
              (post(case, "/result", {"generation": generation, "sequence": 2, "digest": mine}),
               post(case, "/result", {"generation": generation, "sequence": 2, "digest": digest("")}),
               post(case, "/result", {"generation": generation, "sequence": 3, "digest": mine})) ==
              ((200, "applied"), (409, "identity_conflict"), (409, "out_of_order")))
        narrowed = case.run("set", "svc:b", '{"default":3}')
        check("the grants narrowed: the resent request consumed by its receipt, the new one refused and cleared",
              narrowed.returncode == 1
              and narrowed.stderr.startswith("detent: the request left in flight (sequence 2): applied revision=2\n")
              and "detent: set svc:b: refused: HTTP 400 " in narrowed.stderr
              and case.saved() == {"generation": generation, "sequence": 2}, (narrowed, case.saved()))
        restore(case, original)
        after = case.run("set", "svc:c", '{"default":4}')
        check("the grants back: the next set publishes the next sequence",
              (after.returncode, after.stdout, after.stderr) == (0, "applied revision=3\n", ""), after)
    finally:
        case.close()
    # The same with the token rotated (401): /result answers 401 too, so the request is kept.
    case = Case("rotated")
    try:
        saved = applied_unanswered(case)
        old = str(case.credential()["token"])
        original = grant(case, token=os.urandom(32).hex())
        check("/result, the token rotated: 401",
              post(case, "/result", {"generation": saved["generation"], "sequence": 2,
                                     "digest": digest(saved["request"]["body"])}, token=old)[0] == 401)
        rotated = case.run("set", "svc:b", '{"default":3}')
        check("the token rotated: the request kept, both answers printed, exit 1",
              rotated.returncode == 1 and "refused" not in rotated.stderr and "; /result: HTTP 401 " in rotated.stderr
              and case.saved() == saved, (rotated, case.saved()))
        restore(case, original)
        after = case.run("set", "svc:c", '{"default":4}')
        check("the token back: the kept request's receipt, then the next set publishes",
              after.returncode == 0
              and after.stderr == "detent: the request left in flight (sequence 2): applied revision=2\n"
              and after.stdout == "applied revision=3\n", after)
    finally:
        case.close()
    # A namespace the credential lacks (400): /result's out_of_order clears it; later sets publish.
    case = Case("ungranted")
    try:
        case.found()
        grant(case, namespaces=["svc"])
        first = case.run("set", "svc:a", '{"default":1}')
        other = case.run("set", "other:x", '{"default":1}')
        check("a namespace the credential lacks: refused, cleared, the sequence unchanged",
              first.returncode == 0 and other.returncode == 1 and "detent: set other:x: refused: HTTP 400 " in other.stderr
              and "request" not in case.saved() and case.saved()["sequence"] == 1, (first, other, case.saved()))
        later = [case.run("set", "svc:a", f'{{"default":{value}}}') for value in (2, 3)]
        check("the sets in a granted namespace after it publish",
              [(r.returncode, r.stdout) for r in later] == [(0, "applied revision=2\n"), (0, "applied revision=3\n")],
              later)
    finally:
        case.close()
    # The applied request's resend reaches another service of the same CA (404 on every path): kept.
    case = Case("elsewhere")
    endpoint: Endpoint | None = None
    try:
        saved = applied_unanswered(case)
        endpoint = Endpoint(case)
        endpoint.answer(404, "Not Found", '{"error":"unknown_endpoint"}')
        elsewhere = case.run("set", "svc:b", '{"default":3}', env={"DETENT_PRODUCER_CONFIG": str(endpoint.credential)})
        check("another service's 404: the request kept, both answers printed, exit 1",
              elsewhere.returncode == 1 and "refused" not in elsewhere.stderr
              and "; /result: HTTP 404 " in elsewhere.stderr and case.saved() == saved, (elsewhere, case.saved()))
        after = case.run("set", "svc:c", '{"default":4}')
        check("at the authority: the kept request's receipt, then the next set publishes",
              after.returncode == 0
              and after.stderr == "detent: the request left in flight (sequence 2): applied revision=2\n"
              and after.stdout == "applied revision=3\n", after)
    finally:
        if endpoint:
            endpoint.close()
        case.close()
    # An open the authority applied, its answer lost, resent with producer.json's epoch wrong (400): the
    # nonce stays, and the open replays once the epoch is back.
    case = Case("open")
    try:
        case.found()
        nonce = os.urandom(16).hex()
        planted = {"generation": 0, "sequence": 0, "open": {"expected_generation": 0, "nonce": nonce}}
        case.save(planted)
        opened = post(case, "/open", {"expected_generation": 0, "nonce": nonce})
        credential = case.founded / "producer.json"
        right = str(case.credential()["epoch"])
        case.edit(credential, epoch=("0" if right[0] != "0" else "1") + right[1:])
        wrong = case.run("set", "svc:a", '{"default":1}')
        check("the open resent with the epoch wrong: 400, the open and its nonce kept, exit 1",
              opened == (200, "applied") and wrong.returncode == 1 and "detent: the session open: HTTP 400 " in wrong.stderr
              and case.saved() == planted, (opened, wrong, case.saved()))
        case.edit(credential, epoch=right)
        after = case.run("set", "svc:a", '{"default":1}')
        check("the epoch back: the open replays and the set publishes",
              (after.returncode, after.stdout) == (0, "applied revision=1\n") and "open" not in case.saved(), after)
    finally:
        case.close()


def bound() -> None:
    """A request over the authority's default request_bytes (262144) is refused before S is touched:
    exit 1 naming request_bytes, nothing saved or sent; the next set publishes. Linux caps one argv word
    at 128 KiB, so the name and the definition together pass the bound there; macOS takes 600 KB in one."""
    case = Case("bound")
    try:
        case.found()
        first = case.run("set", "svc:a", '{"default":1}')
        check("a new session publishes", (first.returncode, first.stdout) == (0, "applied revision=1\n"), first)
        words = [("svc:" + "k" * 131040, json.dumps({"default": "v" * 131040}))]
        if APPLE:
            words.append(("svc:big", json.dumps({"default": "v" * 600000})))
        for name, definition in words:
            before = snapshot(case.home)
            refused = case.run("set", name, definition)
            check(f"a {len(name) + len(definition)}-byte name and definition: exit 1 naming request_bytes, "
                  "nothing saved or sent",
                  refused.returncode == 1 and "over the authority's default request_bytes (262144); "
                  "nothing was saved or sent" in refused.stderr and snapshot(case.home) == before, refused)
        after = case.run("set", "svc:a", '{"default":2}')
        check("the next set publishes, nothing in flight",
              (after.returncode, after.stdout, after.stderr) == (0, "applied revision=2\n", ""), after)
    finally:
        case.close()


def lower(case: Case) -> None:
    """Founds CASE's authority with request_bytes and definition_bytes 4096."""
    case.found()
    case.stop()
    main = case.founded / "detent-authority.json"
    document = json.loads(main.read_text())
    shutil.rmtree(document["directory"])  # request_bytes is fixed at the store's creation
    case.edit(main, application_limits={"request_bytes": 4096, "definition_bytes": 4096})
    started = case.run("--daemonize", "--port", str(case.port), "--runtime-dir", str(case.runtime),
                       program=authority)
    if started.returncode:
        raise RuntimeError(f"setup: the authority with request_bytes 4096 exited {started.returncode}: "
                           f"{started.stderr}")


def lowered() -> None:
    """F4: an authority founded with request_bytes 4096. Every body over it, inside the socket buffers
    and past them, gets the real 413 read, then /result's out_of_order: refused naming request_bytes,
    cleared, the sequence unchanged, and the next set publishes; a kept request resent over it too.
    The name and the definition share each size, each under Linux's 128 KiB argv word."""
    case = Case("lowered")
    try:
        lower(case)
        first = case.run("set", "svc:a", '{"default":1}')
        check("request_bytes 4096: a small set publishes", (first.returncode, first.stdout) == (0, "applied revision=1\n"),
              first)
        revision = 1
        quick = {"DETENT_SET_DEADLINE_MS": "10000"}
        refused = "refused (larger than the authority's request_bytes): HTTP 413 "
        for size in (5_000, 30_000, 100_000, 200_000, 250_000):
            for attempt in range(3):
                before = case.saved()
                big = case.run("set", "svc:" + "k" * (size // 2), json.dumps({"default": "v" * (size // 2)}),
                               program=twin, env=quick)
                revision += 1
                after = case.run("set", "svc:a", f'{{"default":{revision}}}')
                check(f"a {size}-byte request over request_bytes 4096 (try {attempt + 1}): its 413 read, refused "
                      "through /result, cleared; the next set publishes",
                      big.returncode == 1 and refused in big.stderr and "it is kept" not in big.stderr
                      and (after.returncode, after.stdout, after.stderr) == (0, f"applied revision={revision}\n", "")
                      and case.saved() == before | {"sequence": before["sequence"] + 1}, (big, after, case.saved()))
        # A request kept in flight over request_bytes: its resend is refused through /result, then the new one applies.
        session = case.saved()
        credential = case.credential()
        ahead = session["sequence"] + 1
        body = json.dumps({"cluster": credential["cluster"], "group": credential["group"], "epoch": credential["epoch"],
                           "generation": session["generation"], "sequence": ahead, "namespace": "svc",
                           "operations": [{"key": "svc:kept", "value": {"default": "v" * 100_000}}]},
                          separators=(",", ":"))
        case.save(session | {"request": {"sequence": ahead, "body": body}})
        revision += 1
        resent = case.run("set", "svc:a", f'{{"default":{revision}}}', program=twin, env=quick)
        check("a kept request over request_bytes: its resend refused through /result and cleared, the new set applies",
              resent.returncode == 0 and resent.stderr.startswith(f"detent: the request left in flight (sequence {ahead}): "
                                                                  f"{refused}")
              and resent.stdout == f"applied revision={revision}\n" and case.saved() == session | {"sequence": ahead},
              (resent, case.saved()))
    finally:
        case.close()


def diverged_receipt() -> None:
    """F5 (D256): a state file restored one set behind takes no other set's receipt as its own. Its next
    sequence holds the other state's receipt; a set the authority refuses with a 413 (over request_bytes
    4096) or a 400 (a namespace the credential lacks) asks /result with its own body's digest and gets
    identity_conflict: exit 1, the remedy named, nothing reported applied, the session forgotten; a granted
    set gets the same."""
    case = Case("diverged-receipt")
    try:
        lower(case)
        grant(case, namespaces=["svc"])
        first = case.run("set", "svc:a", '{"default":1}')
        behind = case.saved()
        other = case.run("set", "svc:b", '{"default":2}')
        if (first.stdout, other.stdout) != ("applied revision=1\n", "applied revision=2\n"):
            raise RuntimeError(f"setup: two sets applied: {first}, {other}")
        remedy = "holds no session the authority accepts"
        for what, name, definition in (("over request_bytes (413)", "svc:" + "k" * 2500,
                                        json.dumps({"default": "v" * 2500})),
                                       ("in an ungranted namespace (400)", "other:x", '{"default":3}'),
                                       ("granted, at the taken sequence", "svc:c", '{"default":4}')):
            case.save(behind)
            result = case.run("set", name, definition)
            check(f"a state one set behind, a set {what}: identity_conflict, the remedy named, nothing applied",
                  result.returncode == 1 and ": identity_conflict: " in result.stderr and remedy in result.stderr
                  and "applied" not in result.stdout + result.stderr and case.saved() == NO_SESSION,
                  (result, case.saved()))
    finally:
        case.close()


def kept_carried() -> None:
    """D258: a copy of the state file that carries a kept request (saved, never sent) whose sequence another
    state then took. Its resend never reports the other request's receipt: granted, /transactions answers
    identity_conflict; with the grants narrowed (400), /result answers identity_conflict for the kept
    body's digest. Exit 1, nothing reported applied, the session forgotten (the open then session_fenced)."""
    case = Case("kept-carried")
    try:
        case.found()
        first = case.run("set", "svc:a", '{"default":1}')
        behind = case.saved()
        killed = case.run("set", "svc:k", '{"default":"kept"}', program=twin, env={"DETENT_SET_STOP_AT": "persisted"})
        kept = case.saved()
        case.save(behind)
        other = case.run("set", "svc:b", '{"default":2}')
        if first.returncode or killed.returncode != -signal.SIGKILL or (kept.get("request") or {}).get("sequence") != 2 \
                or other.stdout != "applied revision=2\n":
            raise RuntimeError(f"setup: sequence 2 kept in one copy, taken by the other: {first}, {killed}, {other}")
        mine = digest(kept["request"]["body"])
        asked = post(case, "/result", {"generation": kept["generation"], "sequence": 2, "digest": mine})
        check("/result for the kept body's digest at the taken sequence: identity_conflict",
              asked == (409, "identity_conflict"), asked)
        for what in ("granted", "the grants narrowed (400, then /result)"):
            if what != "granted":
                grant(case, namespaces=["other"])
            case.save(kept)
            result = case.run("set", "svc:c", '{"default":3}')
            check(f"the carried kept request, {what}: identity_conflict, nothing applied, the session forgotten",
                  result.returncode == 1
                  and result.stderr.startswith("detent: the request left in flight (sequence 2): identity_conflict: ")
                  and "\ndetent: the session open: session_fenced: " in result.stderr
                  and "applied" not in result.stdout + result.stderr and case.saved() == NO_SESSION,
                  (result, case.saved()))
    finally:
        case.close()


def same_bytes() -> None:
    """D257, D258: a request is its bytes at (producer, generation, sequence). A state restored one set
    behind that issues the bytes its next sequence already carried is that request: the earlier receipt,
    exit 0, while the key reads the later revision. Its next set in other bytes is identity_conflict, the
    session forgotten; the state never behind still publishes."""
    case = Case("same-bytes")
    try:
        case.found()
        first = case.run("set", "svc:a", '{"default":1}')
        behind = case.saved()
        later = [case.run("set", "svc:a", f'{{"default":{value}}}') for value in (2, 3)]
        ahead = case.saved()
        if [r.stdout for r in (first, *later)] != [f"applied revision={n}\n" for n in (1, 2, 3)]:
            raise RuntimeError(f"setup: revisions 1, 2 and 3: {first}, {later}")
        case.save(behind)
        replay = case.run("set", "svc:a", '{"default":2}')
        check("the restored state's identical bytes: the earlier receipt (applied revision=2), exit 0, sequence 2",
              (replay.returncode, replay.stdout, replay.stderr) == (0, "applied revision=2\n", "")
              and case.saved() == behind | {"sequence": 2}, (replay, case.saved()))
        check("the key still reads the later definition", read_until(case, "svc:a", "3", 20))
        other = case.run("set", "svc:a", '{"default":7}')
        check("its next set, other bytes at a taken sequence: identity_conflict, the session forgotten",
              other.returncode == 1 and ": identity_conflict: " in other.stderr and case.saved() == NO_SESSION,
              (other, case.saved()))
        case.save(ahead)
        forward = case.run("set", "svc:a", '{"default":4}')
        check("the state never behind publishes the next sequence (applied revision=4)",
              (forward.returncode, forward.stdout) == (0, "applied revision=4\n"), forward)
    finally:
        case.close()


def remedy() -> None:
    """D258: the remedy a diverged status names works from a state file with a session. A state one set
    behind meets identity_conflict and forgets its session; its next set's open meets the live session
    (session_fenced); after a new producer name the next set opens a session and publishes."""
    case = Case("remedy")
    try:
        case.found()
        first = case.run("set", "svc:a", '{"default":1}')
        copy = case.saved()
        second = case.run("set", "svc:b", '{"default":2}')
        if (first.stdout, second.stdout) != ("applied revision=1\n", "applied revision=2\n"):
            raise RuntimeError(f"setup: revisions 1 and 2: {first}, {second}")
        named = "give the credential a new producer name"
        case.save(copy)
        diverged = case.run("set", "svc:c", '{"default":3}')
        check("a state one set behind: identity_conflict naming the remedy, the session forgotten",
              diverged.returncode == 1 and ": identity_conflict: " in diverged.stderr and named in diverged.stderr
              and case.saved() == NO_SESSION, (diverged, case.saved()))
        fenced = case.run("set", "svc:c", '{"default":3}')
        check("before the remedy: the open meets the live session, session_fenced naming the remedy",
              fenced.returncode == 1 and "detent: the session open: session_fenced: " in fenced.stderr
              and named in fenced.stderr and case.saved() == NO_SESSION, (fenced, case.saved()))
        grant(case, producer="cli2")
        after = case.run("set", "svc:c", '{"default":3}')
        check("after a new producer name: a new session publishes (applied revision=3)",
              (after.returncode, after.stdout, after.stderr) == (0, "applied revision=3\n", "")
              and case.saved() == {"generation": 2, "sequence": 1}, (after, case.saved()))
    finally:
        case.close()


def reopened(case: Case, kept: dict[str, object], name: str) -> None:
    """The second half of `renamed` and `lost_reopens`: after the remedy, B opens a session of the new
    name and publishes svc:a 3; then A's kept request (sequence 2, applied under the old name at revision
    2, its answer lost) is resent. It addresses no session it opened (D262): session_fenced, nothing
    applied again, svc:a still 3 at revision 3, A's session forgotten."""
    grant(case, producer="cli2")
    b = case.run("set", "svc:a", '{"default":3}')
    check(f"{name}: B opens the new name's session, the generation after every one issued (2), revision 3",
          (b.returncode, b.stdout) == (0, "applied revision=3\n") and case.saved() == {"generation": 2, "sequence": 1}
          and strong_read(case, "svc:a") == "3@3", (b, case.saved(), strong_read(case, "svc:a")))
    case.save(kept)
    resent = case.run("set", "svc:c", '{"default":4}')
    now = strong_read(case, "svc:a")
    check(f"{name}: A's kept request meets session_fenced, nothing applied again, svc:a 3 at revision 3",
          resent.returncode == 1
          and resent.stderr.startswith("detent: the request left in flight (sequence 2): session_fenced: ")
          and "\ndetent: the session open: session_fenced: " in resent.stderr
          and "applied" not in resent.stdout + resent.stderr and case.saved() == NO_SESSION and now == "3@3"
          and strong_read(case, "svc:c") == "absent", (resent, case.saved(), now))


def renamed() -> None:
    """D262: exactly once across the remedy. A keeps sequence 2, applied under `cli` at revision 2 with its
    answer lost; B, a copy one set behind, meets identity_conflict and forgets its session (D258); the
    producer is renamed `cli2`. B's new session and A's kept request: `reopened`."""
    case = Case("renamed")
    try:
        kept = applied_unanswered(case)
        if strong_read(case, "svc:a") != "2@2":
            raise RuntimeError(f"setup: svc:a 2 at revision 2: {strong_read(case, 'svc:a')}")
        case.save({"generation": kept["generation"], "sequence": 1})
        diverged = case.run("set", "svc:b", '{"default":9}')
        if diverged.returncode != 1 or ": identity_conflict: " not in diverged.stderr or case.saved() != NO_SESSION:
            raise RuntimeError(f"setup: B diverged and forgot its session: {diverged}, {case.saved()}")
        reopened(case, kept, "renamed")
    finally:
        case.close()


def lost_reopens() -> None:
    """D262: `renamed` with B a removed state file, the remedy for a lost file: its open meets the live
    session (session_fenced), then the rename and `reopened`."""
    case = Case("lost-reopens")
    try:
        kept = applied_unanswered(case)
        case.state_file().unlink()
        fenced = case.run("set", "svc:b", '{"default":9}')
        # Its open's nonce is fresh: it cannot replay the live session's open, which it never sent.
        check("lost_reopens: the removed file's open meets the live session: session_fenced, nothing applied",
              fenced.returncode == 1 and "detent: the session open: session_fenced: " in fenced.stderr
              and strong_read(case, "svc:b") == "absent", (fenced, strong_read(case, "svc:b")))
        reopened(case, kept, "lost_reopens")
    finally:
        case.close()


def copy_joins() -> None:
    """D262: a copy that never diverged does not join the new name's session. A is at sequence 2; B, one
    set behind, diverges and, after the rename, publishes twice in `cli2`. A's next set meets
    session_fenced: exit 1, nothing applied, its session forgotten; B's next set still publishes."""
    case = Case("copy-joins")
    try:
        case.found()
        first = case.run("set", "svc:a", '{"default":1}')
        behind = case.saved()
        second = case.run("set", "svc:a", '{"default":2}')
        a = case.saved()
        case.save(behind)
        diverged = case.run("set", "svc:b", '{"default":9}')
        if (first.stdout, second.stdout) != ("applied revision=1\n", "applied revision=2\n") \
                or diverged.returncode != 1 or case.saved() != NO_SESSION:
            raise RuntimeError(f"setup: A at sequence 2, B diverged: {first}, {second}, {diverged}")
        grant(case, producer="cli2")
        b = [case.run("set", "svc:x", f'{{"default":{n}}}') for n in (5, 6)]
        b_state = case.saved()
        check("copy_joins: B publishes twice in the new name's session (generation 2), revisions 3 and 4",
              [r.stdout for r in b] == ["applied revision=3\n", "applied revision=4\n"]
              and b_state == {"generation": 2, "sequence": 2}, (b, b_state))
        case.save(a)
        joined = case.run("set", "svc:y", '{"default":7}')
        check("copy_joins: A's next set meets session_fenced, nothing applied, its session forgotten",
              joined.returncode == 1 and joined.stderr.startswith("detent: set svc:y: session_fenced: ")
              and "applied" not in joined.stdout + joined.stderr and case.saved() == NO_SESSION
              and strong_read(case, "svc:y") == "absent", (joined, case.saved()))
        case.save(b_state)
        again = case.run("set", "svc:x", '{"default":8}')
        check("copy_joins: B's next set publishes (applied revision=5) and svc:x reads 8 at revision 5",
              (again.returncode, again.stdout) == (0, "applied revision=5\n") and strong_read(case, "svc:x") == "8@5",
              (again, strong_read(case, "svc:x")))
    finally:
        case.close()


def sibling() -> None:
    """D252: detent set execs the detent-agent beside detent's own executable, never PATH's or argv[0]'s."""
    root = scratch / "sibling"
    lonely, linked, decoys = root / "lonely", root / "linked", root / "path"
    for directory in (lonely, linked, decoys):
        directory.mkdir(parents=True)
    for directory in (linked, decoys):
        decoy = directory / "detent-agent"
        decoy.write_text("#!/bin/sh\necho decoy >&2\nexit 3\n")
        decoy.chmod(0o755)
    shutil.copy2(detent, lonely / "detent")
    (linked / "detent").symlink_to(detent)
    env = {"PATH": f"{decoys}:/usr/bin:/bin"}
    args = ["set", "svc:k", '{"default":1}']
    alone = run([str(lonely / "detent"), *args], env, 60)
    want = message("detent: set runs in the detent-agent beside detent: cannot execute "
                   f"{os.path.realpath(lonely)}/detent-agent: No such file or directory\n")
    check("no detent-agent beside detent: exit 1 naming it", (alone.returncode, alone.stderr) == (1, want), alone)
    through = run([str(linked / "detent"), *args], env, 60)
    check("detent through a link beside a decoy runs the agent beside its own executable",
          (through.returncode, through.stderr) == (1, UNLOCATED), through)
    looked = run(["detent", *args], {"PATH": f"{linked}:{decoys}:/usr/bin:/bin"}, 60)
    check("detent found on PATH runs the agent beside its own executable, not PATH's",
          (looked.returncode, looked.stderr) == (1, UNLOCATED), looked)


def main() -> int:
    global detent, authority, twin, scratch
    detent, authority, twin = (Path(a).resolve() for a in sys.argv[1:4])
    for program in (detent, authority, twin):
        if not program.exists():
            print(f"setup: {program} is missing")
            return 2
    Path(".scratch").mkdir(exist_ok=True)
    # The root names the words the checks look for, so a check that reads a path fails on every run.
    scratch = Path(tempfile.mkdtemp(prefix="set.refused.applied.", dir=".scratch")).resolve()
    chosen = {str(scratch): "SCRATCH"} | {str(program.parent): "BIN" for program in (detent, authority, twin)}
    roots[:] = sorted(chosen.items(), key=lambda item: -len(item[0]))
    try:
        tests = (set_then_get, kill_retry, no_credential, planted_state, outcomes, answers, refusals, bound, lowered,
                 diverged_receipt, kept_carried, same_bytes, remedy, renamed, lost_reopens, copy_joins, sibling)
        # TEST_SET_CASES=a,b runs only those cases: a mutant's job names the cases that kill it.
        only = {name for name in os.environ.get("TEST_SET_CASES", "").split(",") if name}
        for test in tests:
            if not only or test.__name__ in only:
                test()
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
