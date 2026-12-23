"""detent set, the producer command, as one user (design quickstart-zero-config.md C4; D5, R1, R2).

A founded authority of one per case (a fresh HOME, its own port), whose founded producer.json and
managed.json are given that port. detent set runs in the detent-agent beside detent (D252); TWIN is
detent-agent's test-only build, run as `TWIN set ...`, that stops (DETENT_SET_STOP_AT) or holds
(DETENT_SET_HOLD_AT) at a named phase. Root and a second login user are test_set_container.sh's.
Prints one PASS or FAIL line per check; exits 1 on any FAIL.
Usage: test_set.py DETENT DETENT_AUTHORITY TWIN
"""

from __future__ import annotations

import json
import os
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
              between.returncode == 1 and str(case.root / "absent.json") in between.stderr, between)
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
        account = "_detent" if APPLE else "detent"
        remedy = system.stderr.rstrip("\n").rpartition("; the system authority's founded credential is its account's: run ")
        words = shlex.split(remedy[2])
        check("--system as a login user names the command for the service account",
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
    request with the reply set last. It gives the answers the founded authority's limits keep out of
    reach (its request_bytes and results cannot change after founding). Read whole, it reads the body
    before answering; reset, it reads only the head, answers (or not, with no reply) and closes with
    SO_LINGER 0, as a server that answers at headers-complete and resets."""

    def __init__(self, case: Case) -> None:
        self.port = lease_ports(1)[0]
        self.reply: bytes | None = b""
        self.reset = False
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

    def answer(self, status: int, reason: str, body: str, reset: bool = False) -> None:
        self.raw((f"HTTP/1.1 {status} {reason}\r\nContent-Type: application/json\r\n"
                  f"Content-Length: {len(body)}\r\nConnection: close\r\n\r\n{body}").encode(), reset)

    def raw(self, reply: bytes | None, reset: bool = False) -> None:
        self.reply, self.reset = reply, reset

    def serve(self) -> None:
        while not self.stopped.is_set():
            try:
                raw, _ = self.listener.accept()
            except OSError:
                continue
            try:
                raw.settimeout(10)
                with self.context.wrap_socket(raw, server_side=True) as connection:
                    reply, reset = self.reply, self.reset
                    data = b""
                    while b"\r\n\r\n" not in data and (chunk := connection.recv(65536)):
                        data += chunk
                    head, _, body = data.partition(b"\r\n\r\n")
                    length = next((int(line.split(b":", 1)[1]) for line in head.split(b"\r\n")
                                   if line.lower().startswith(b"content-length:")), 0)
                    while not reset and len(body) < length and (chunk := connection.recv(65536)):
                        body += chunk
                    if reply:
                        connection.sendall(reply)
                    if reset:
                        connection.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0))
            except OSError:
                pass

    def close(self) -> None:
        self.stopped.set()
        self.thread.join()
        self.listener.close()
        release_ports([self.port])


def outcomes() -> None:
    """The founded authority's own answers: a diverged status (unknown_session, out_of_order,
    identity_conflict, session_fenced) clears the request and keeps the state file's sequence."""
    case = Case("outcomes")
    try:
        case.found()
        # A state file whose session the authority never opened: unknown_session.
        case.save({"generation": 1, "sequence": 0})
        unknown = case.run("set", "svc:a", '{"default":1}')
        check("unknown_session exits 1 naming the remedy, the sequence unchanged",
              unknown.returncode == 1 and "unknown_session" in unknown.stderr and "a new producer name" in unknown.stderr
              and case.saved() == {"generation": 1, "sequence": 0}, (unknown, case.saved()))
        case.state_file().unlink()
        for revision in (1, 2):
            first = case.run("set", "svc:a", f'{{"default":{revision}}}')
            check(f"a new session publishes revision {revision}",
                  (first.returncode, first.stdout) == (0, f"applied revision={revision}\n"), first)
        session = case.saved()
        generation, sequence = session["generation"], session["sequence"]
        check("the session took sequence 2", sequence == 2, session)
        # The founded authority's own answers that leave its high-water mark (2) keep the file's sequence.
        rows = (
            ("out_of_order", {"generation": generation, "sequence": sequence + 2}),
            ("identity_conflict", {"generation": generation, "sequence": sequence - 1}),
            ("session_fenced", {"generation": generation + 1, "sequence": sequence}),
        )
        for status, planted in rows:
            case.save(planted)
            refused = case.run("set", "svc:a", '{"default":4}')
            check(f"{status} exits 1 naming the remedy, the sequence unchanged",
                  refused.returncode == 1 and f": {status}: " in refused.stderr and "a new producer name" in refused.stderr
                  and case.saved() == planted, (refused, case.saved()))
        # A request in flight answered out_of_order is cleared, the sequence unchanged, before the new one.
        credential = case.credential()
        ahead = sequence + 2
        body = json.dumps({"cluster": credential["cluster"], "group": credential["group"], "epoch": credential["epoch"],
                           "generation": generation, "sequence": ahead + 1, "namespace": "svc",
                           "operations": [{"key": "svc:a", "value": {"default": 5}}]}, separators=(",", ":"))
        case.save({"generation": generation, "sequence": ahead, "request": {"sequence": ahead + 1, "body": body}})
        resent = case.run("set", "svc:a", '{"default":4}')
        check("a request in flight answered out_of_order: cleared, the sequence unchanged",
              resent.returncode == 1
              and resent.stderr.startswith(f"detent: the request left in flight (sequence {ahead + 1}): out_of_order: ")
              and case.saved() == {"generation": generation, "sequence": ahead}, (resent, case.saved()))
        case.save(session)
        last = case.run("set", "svc:a", '{"default":4}')
        check("the session's own state publishes the next sequence",
              (last.returncode, last.stdout) == (0, "applied revision=3\n") and case.saved()["sequence"] == sequence + 1,
              (last, case.saved()))
    finally:
        case.close()


# Every answer detent set can receive (producer.cc's table, producer-state.md's Answers): the HTTP
# status, its body, the exit, and the request after it: consumed (cleared, the sequence the request's),
# cleared (the sequence unchanged) or kept (in flight, sent first by the next set).
def reply(status: str, **fields: object) -> str:
    return json.dumps({"status": status, "revision": 7, "generation": 1} | fields)


ANSWERS = (
    (200, "OK", reply("applied"), 0, "consumed"),
    (200, "OK", reply("no_change"), 0, "consumed"),
    (409, "Conflict", reply("conflict"), 1, "consumed"),
    (429, "Too Many Requests", reply("capacity"), 1, "consumed"),
    (409, "Conflict", reply("exhausted"), 1, "consumed"),
    (409, "Conflict", reply("unknown_session"), 1, "cleared"),
    (409, "Conflict", reply("session_fenced"), 1, "cleared"),
    (409, "Conflict", reply("out_of_order"), 1, "cleared"),
    (409, "Conflict", reply("result_unavailable"), 1, "cleared"),
    (409, "Conflict", reply("identity_conflict"), 1, "cleared"),
    (409, "Conflict", reply("a_status_of_a_later_authority"), 1, "kept"),
    (400, "Bad Request", '{"error":"invalid_request","detail":"x"}', 1, "cleared"),
    (404, "Not Found", '{"error":"unknown_endpoint"}', 1, "cleared"),
    (413, "Payload Too Large", "Payload Too Large\n", 1, "cleared"),
    (431, "Request Header Fields Too Large", "", 1, "cleared"),
    (401, "Unauthorized", '{"error":"unauthorized"}', 1, "kept"),
    (403, "Forbidden", '{"error":"publish_forbidden"}', 1, "kept"),
    (409, "Conflict", '{"error":"session_busy"}', 75, "kept"),
    (429, "Too Many Requests", '{"error":"producer_busy"}', 75, "kept"),
    (500, "Internal Server Error", "", 75, "kept"),
    (503, "Service Unavailable", '{"error":"outcome_unknown"}', 75, "kept"),
    (200, "OK", '{"revision":7}', 1, "kept"),
    (302, "Found", "", 1, "kept"),
)


def answers() -> None:
    """Each answer of the table, from an idle session: its exit and the state file after it. Then the
    transport: a reply that is no HTTP, and a reset after the head with and without a 413."""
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
                  env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
            case.save(session)
            result = case.run("set", "svc:b", '{"default":1}', program=program, env=env or elsewhere)
            saved = case.saved()
            request = saved.get("request") or {}
            state = {"consumed": saved == session | {"sequence": sequence + 1},
                     "cleared": saved == session,
                     "kept": saved.get("sequence") == sequence and request.get("sequence") == sequence + 1
                     and '"key":"svc:b"' in str(request.get("body"))}
            message = {75: "the outcome is unknown at the deadline", 0: "", 1: ""}[want_exit]
            check(f"{name}: exit {want_exit}, the request {want}",
                  result.returncode == want_exit and state[want] and message in result.stderr
                  and ("it is kept in" in result.stderr) == (want == "kept"),
                  (result, saved))
            return result

        for status, reason, body, want_exit, want in ANSWERS:
            endpoint.answer(status, reason, body)
            kind = json.loads(body).get("status", "no status") if body.startswith("{") else "no status"
            result = after(f"HTTP {status} {kind}", want_exit, want)
            if status == 413:
                check("a 413 names request_bytes",
                      "refused (larger than the authority's request_bytes): HTTP 413 Payload Too Large" in result.stderr,
                      result)
        endpoint.raw(b"NOT HTTP\r\n\r\n")
        after("a reply that is no HTTP response", 1, "kept")
        endpoint.answer(413, "Payload Too Large", "Payload Too Large\n", reset=True)
        early = after("413 at the head, then a reset (SO_LINGER 0)", 1, "cleared")
        check("the early 413 names request_bytes", "(larger than the authority's request_bytes)" in early.stderr, early)
        # A reset with no answer, through detent itself (the 30 s deadline): exit 75 passes through the
        # exec, the request kept; the next set against the authority sends it first, applied once.
        endpoint.raw(None, reset=True)
        after("a reset at the head with no answer, through detent", 75, "kept", program=detent,
              env={"DETENT_PRODUCER_CONFIG": str(endpoint.credential)})
        resumed = case.run("set", "svc:c", '{"default":1}')
        check("the authority then applies the kept request, and the next set publishes",
              resumed.returncode == 0 and resumed.stderr.startswith(f"detent: the request left in flight (sequence "
                                                                    f"{sequence + 1}): applied revision=2")
              and resumed.stdout == "applied revision=3\n" and case.saved() == session | {"sequence": sequence + 2},
              (resumed, case.saved()))
    finally:
        if endpoint:
            endpoint.close()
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
    alone = subprocess.run([str(lonely / "detent"), *args], env=env, capture_output=True, text=True, timeout=60)
    want = ("detent: set runs in the detent-agent beside detent: cannot execute "
            f"{os.path.realpath(lonely)}/detent-agent: No such file or directory\n")
    check("no detent-agent beside detent: exit 1 naming it", (alone.returncode, alone.stderr) == (1, want), alone)
    through = subprocess.run([str(linked / "detent"), *args], env=env, capture_output=True, text=True, timeout=60)
    check("detent through a link beside a decoy runs the agent beside its own executable",
          (through.returncode, through.stderr) == (1, UNLOCATED), through)
    looked = subprocess.run(["detent", *args], env={"PATH": f"{linked}:{decoys}:/usr/bin:/bin"},
                            capture_output=True, text=True, timeout=60)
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
    scratch = Path(tempfile.mkdtemp(prefix="set.", dir=".scratch")).resolve()
    try:
        for test in (set_then_get, kill_retry, no_credential, planted_state, outcomes, answers, bound, sibling):
            test()
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
