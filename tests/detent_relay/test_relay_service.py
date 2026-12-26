"""The relay's namespace mirror over HTTP (namespace-s8, "The service").

Three detent-authority voters; relay A reads them, relay B reads A, both as W8 readers with a credential.
A1: every block, base and section, and every W5/W6 answer (none, another incarnation, R = 0 ..
head + 1, raw and zstd), is byte-identical at the authority, A and B, and on A's and B's disks,
also when every other W5 next answers `409 session_busy`; the answer at no cursor, read here
without HttpUpstream, equals the probe's at every endpoint. Relay C reads past a voter that
refuses (503) within one sync, and past one that lags behind its mirror to the current one; a
sync whose voter seals past its first file (404) between its layouts and its file request reads the
layouts again and counts no failure (RELAY_SERVICE_C_MOVES=1 runs that alone, as `test_relay_service_c_moves`).
A2: A and B restart, fetch no file their mirror holds, and answer unchanged. At rest the relays
wait on their upstreams and make no sync (relay-mirror-idle-wake).
A3: the relays refuse member routes and a `voters` configuration and link no consensus.
A5: a voter cut off from its leader (two voters stopped) refuses both history routes 503 `not_ready`,
its read lease ended, while its `/health` reports it not ready, also from its return when it was
stopped itself; relay D, reading it first, adopts nothing from it at its start and syncs nothing from
it at D's seal, then converges with the live quorum once one voter resumes (voter-read-freshness A2,
D101).

    test_relay_service.py DETENT-AUTHORITY DETENT-RELAY RELAY-PROBE CERTIFICATES
"""

from __future__ import annotations

import hashlib
import http.client
import http.server
import itertools
import json
import os
import shutil
import signal
import ssl
import subprocess
import sys
import threading
import time
from collections.abc import Callable
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
from ports import lease_ports  # noqa: E402
from test_relay_write_retry import churn_changes_every_write  # noqa: E402
from test_relay_write_retry_ops import churn_operations  # noqa: E402

CONTEXT = {
    "cluster": "63" + "00" * 15,
    "group": "67" + "00" * 15,
    "epoch": "65" + "00" * 15,
}
WRITER = "a1" * 16  # the producer
FIRST = "d4" * 16  # a second producer, which opens first
MIRROR = "b2" * 16  # relay A at the authority
READER = "c3" * 16  # downstream readers at either relay, and relay B at A
NAMES = ["a", "b", "c", "d"]  # "d" is written rarely: its small roll-ups stay sections
# Small seals and roll-ups, and a cut once the younger blocks reach the live bytes (alpha 1), so a short
# run reaches bases, blocks and the sections between roll-ups. The enabling entry's first bases exist only
# for namespaces written before it, so a base must come from a cut.
LAYOUT = {
    "seal_transactions": 3,
    "period": 4,
    "carry_bytes": 64,
    "carry_count": 2,
    "alpha_num": 1,
    "alpha_den": 1,
}


def check(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


class Proxy:
    """A TLS proxy in front of one voter that forwards every request unchanged, except: when `busy`,
    it answers every other W5 next `409 session_busy` itself, as a voter does while the session's
    previous answer retires; when `lagging`, it answers every layouts request with the first one it
    forwarded, as a voter cut off from the quorum did before A5; when `closed`, it answers
    everything 503 `not_ready`, as a voter that knows no live leader answers its history routes.
    `refused` counts the voter's own 503 `not_ready` answers it forwarded; `before_file`, once set,
    runs once before the next file request is forwarded."""

    def __init__(
        self,
        certificates: Path,
        context: ssl.SSLContext,
        upstream: int,
        busy: bool = False,
    ) -> None:
        self.busy, self.lagging, self.closed, self.stale = 0, False, False, 0
        self.refused = 0
        self.before_file: Callable[[bytes], None] | None = None
        self.first: tuple[int, dict[str, str], bytes] | None = None
        nexts = itertools.count()
        proxy = self

        class Handler(http.server.BaseHTTPRequestHandler):
            protocol_version = "HTTP/1.1"

            def do_POST(self) -> None:
                body = self.rfile.read(int(self.headers.get("Content-Length", "0")))
                if proxy.closed:
                    self.answer(
                        503,
                        {"Content-Type": "application/json"},
                        b'{"error":"not_ready"}',
                    )
                    return
                if (
                    busy
                    and self.path == "/distribution/session/next"
                    and next(nexts) % 2
                ):
                    proxy.busy += 1
                    self.answer(
                        409,
                        {"Content-Type": "application/json"},
                        b'{"error":"session_busy"}',
                    )
                    return
                if self.path == "/history/file" and proxy.before_file:
                    hook, proxy.before_file = proxy.before_file, None
                    hook(body)
                layouts = self.path == "/history/layouts"
                if layouts and proxy.lagging and proxy.first:
                    proxy.stale += 1
                    self.answer(*proxy.first)
                    return
                # A relay's parked next waits up to 30 s.
                connection = http.client.HTTPSConnection(
                    "localhost", upstream, context=context, timeout=45
                )
                try:
                    connection.request(
                        "POST",
                        self.path,
                        body,
                        {
                            "Authorization": self.headers["Authorization"],
                            "Content-Type": "application/json",
                            "Connection": "close",
                        },
                    )
                    response = connection.getresponse()
                    headers = {
                        k: v
                        for k, v in response.getheaders()
                        if k.lower() == "content-type"
                        or k.lower().startswith("x-detent-")
                    }
                    answer = (response.status, headers, response.read())
                    if answer[0] == 503 and b'"not_ready"' in answer[2]:
                        proxy.refused += 1
                    if layouts and answer[0] == 200 and not proxy.first:
                        proxy.first = answer
                except (OSError, http.client.HTTPException):
                    answer = (502, {"Content-Type": "application/json"}, b"{}")
                finally:
                    connection.close()
                self.answer(*answer)

            def answer(self, status: int, headers: dict[str, str], body: bytes) -> None:
                self.send_response(status)
                for name, value in headers.items():
                    self.send_header(name, value)
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Connection", "close")
                self.end_headers()
                self.wfile.write(body)

            def log_message(self, *_: Any) -> None:
                pass

        tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        tls.load_cert_chain(
            str(certificates / "one.pem"), str(certificates / "one.key")
        )
        self.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.server.socket = tls.wrap_socket(self.server.socket, server_side=True)
        self.port = int(self.server.server_address[1])
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def close(self) -> None:
        self.server.shutdown()
        self.server.server_close()


def private(path: Path, value: dict[str, Any]) -> Path:
    path.write_text(json.dumps(value))
    path.chmod(0o600)
    return path


def private_authority(path: Path, configuration: dict[str, Any]) -> Path:
    """The authority's detent-authority.json beside its one private secrets file (`secrets`, by path)."""
    secrets = private(
        path.with_name(f"{path.stem}-secrets.json"),
        {"credentials": configuration["credentials"]},
    )
    main = {k: v for k, v in configuration.items() if k != "credentials"}
    return private(path, main | {"secrets": secrets.name})


def private_relay(path: Path, configuration: dict[str, Any]) -> Path:
    """The relay's detent-relay.json beside its one private secrets file (`secrets`, by path)."""
    mirror = dict(configuration["mirror"])
    secrets = {
        "credentials": configuration["credentials"],
        "upstream_token": mirror.pop("token"),
    }
    secrets_path = private(path.with_name(f"{path.stem}-secrets.json"), secrets)
    main = {k: v for k, v in configuration.items() if k != "credentials"}
    main |= {"mirror": mirror, "secrets": secrets_path.name}
    path.write_text(json.dumps(main))
    return path


class Run:
    def __init__(
        self, authority: Path, relay: Path, probe: Path, certificates: Path
    ) -> None:
        self.authority, self.relay, self.prober, self.certificates = (
            authority,
            relay,
            probe,
            certificates,
        )
        self.directory = Path.cwd() / ".scratch" / f"relay-service-{os.getpid()}"
        self.directory.mkdir(parents=True)
        self.context = ssl.create_default_context(cafile=str(certificates / "ca.pem"))
        self.peers = lease_ports(3)
        self.http = lease_ports(3)
        self.relay_ports = dict(zip(NAMES, lease_ports(4)))
        self.upstreams: dict[str, tuple[list[int], str]] = {}
        self.mirror_options: dict[str, dict[str, Any]] = {}
        self.children: dict[str, subprocess.Popen[bytes]] = {}
        self.paused: set[int] = set()  # voters stopped with SIGSTOP
        self.sequence = 0
        self.generation = 0  # the session's, which write("/open") records
        self.leading: int | None = None
        self.started = time.monotonic()
        self.answers: dict[str, dict[str, Any]] = {}
        self.idle_seal_after = int(os.environ.get("RELAY_SERVICE_IDLE_SEAL_AFTER", "0"))
        self.moves_c = bool(os.environ.get("RELAY_SERVICE_C_MOVES"))
        self.moved_c = 0  # the writes that took C's first file away

    def diagnosis(self) -> str:
        """Each voter's health and the last probed answers' files, for a failure's log."""
        lines = []
        for index, port in enumerate(self.http):
            health = self.health(port) or {}
            fields = {
                k: health.get(k)
                for k in ("role", "term", "committed", "applied", "ready")
            }
            lines.append(f"voter {index} (paused {index in self.paused}): {fields}")
        for name, answer in self.answers.items():
            lines.append(
                f"{name}: {[file['name'] for file in answer.get('files', [])]}"
            )
        return "\n".join(lines)

    # Processes.
    def start(self, name: str, command: list[str]) -> None:
        log = (self.directory / f"{name}.log").open("ab")
        self.children[name] = subprocess.Popen(
            command, stdout=log, stderr=subprocess.STDOUT
        )
        log.close()

    def pause(self, index: int) -> None:
        self.children[f"voter-{index}"].send_signal(signal.SIGSTOP)
        self.paused.add(index)
        if self.leading == index:
            self.leading = None

    def resume(self, index: int) -> None:
        self.children[f"voter-{index}"].send_signal(signal.SIGCONT)
        self.paused.discard(index)

    def stop(self, name: str) -> None:
        child = self.children.pop(name)
        child.send_signal(signal.SIGCONT)
        child.send_signal(signal.SIGTERM)
        try:
            child.wait(20)
        except subprocess.TimeoutExpired:
            child.kill()
            child.wait()
            raise AssertionError(f"{name} did not stop on SIGTERM")

    def voters(self, count: int = 3) -> None:
        """Starts voters 0 to `count` - 1, of a group of `count`; a group of 1 is a single voter."""
        for index, path in enumerate(self.configure(count)):
            self.start(
                f"voter-{index}",
                [
                    str(self.authority),
                    "--config",
                    str(path),
                    "--port",
                    str(self.http[index]),
                    "--runtime-dir",
                    str(self.directory / f"runtime-{index}"),
                ],
            )

    def configure(self, count: int = 3, backend: str = "native") -> list[Path]:
        """Writes the configurations of voters 0 to `count` - 1; `backend` is Linux's storage backend."""
        voters = []
        paths = []
        for index, node in enumerate(("one", "two", "three")):
            pin = (self.certificates / f"{node}.spki").read_text().strip()
            voters.append(
                {
                    "id": index + 1,
                    "host": "127.0.0.1",
                    "port": self.peers[index],
                    "spki_sha256": pin,
                }
            )
        voters = voters[:count]
        for index, node in enumerate(("one", "two", "three")[:count]):
            tls = {
                "certificate": str(self.certificates / f"{node}.pem"),
                "key": str(self.certificates / f"{node}.key"),
                "ca": str(self.certificates / "ca.pem"),
            }
            configuration = CONTEXT | {
                "node": index + 1,
                "voters": voters,
                "directory": str(self.directory / f"state-{index}"),
                "peer_tls": tls,
                "publisher_tls": tls,
                "publisher_bind": "127.0.0.1",
                "publisher_name": "localhost",
                "application_limits": {
                    "state_bytes": 8 << 20,
                    "layout": LAYOUT
                    | {
                        "seal_transactions": int(
                            os.environ.get("RELAY_SERVICE_SEAL_TRANSACTIONS", "3")
                        )
                    },
                },  # files stay under a peer fetch
                "credentials": [
                    {"token": WRITER, "producer": "writer", "namespaces": NAMES},
                    {"token": FIRST, "producer": "first", "namespaces": NAMES},
                    {
                        "token": MIRROR,
                        "producer": "relay",
                        "principal": "relay",
                        "publish": False,
                        "namespaces": ["*"],
                    },
                ],
            }
            if count == 1:
                for key in ("node", "voters", "peer_tls"):
                    del configuration[key]
            if sys.platform.startswith("linux"):
                configuration["storage_backend"] = backend
            paths.append(
                private_authority(self.directory / f"voter-{index}.json", configuration)
            )
        return paths

    def relay_configuration(
        self, name: str, upstreams: list[int], token: str, **extra: Any
    ) -> Path:
        configuration = {
            "address": "127.0.0.1",
            "port": self.relay_ports[name],
            "hostname": "localhost",
            "certificate": str(self.certificates / "one.pem"),
            "private_key": str(self.certificates / "one.key"),
            "ca": str(self.certificates / "ca.pem"),
            "mirror": {
                "directory": str(self.directory / f"mirror-{name}"),
                "cluster": CONTEXT["cluster"],
                "namespaces": NAMES,
                "upstreams": [
                    {"address": "127.0.0.1", "port": port} for port in upstreams
                ],
                "token": token,
                "interval_ms": 100,
            }
            | self.mirror_options.get(name, {}),
            "credentials": [
                {
                    "token": READER,
                    "principal": "reader",
                    "policy_epoch": 1,
                    "namespaces": ["*"],
                }
            ],
        } | extra
        return private_relay(self.directory / f"relay-{name}.json", configuration)

    def start_relay(self, name: str) -> None:
        path = self.relay_configuration(name, *self.upstreams[name])
        self.start(
            f"relay-{name}",
            [
                str(self.relay),
                "--config",
                str(path),
                "--runtime-dir",
                str(self.directory / f"relay-run-{name}"),
            ],
        )

    # HTTP.
    def call(
        self,
        port: int,
        path: str,
        body: dict[str, Any] | None = None,
        token: str = WRITER,
    ) -> tuple[int, bytes]:
        connection = http.client.HTTPSConnection(
            "localhost", port, context=self.context, timeout=10
        )
        try:
            headers = {"Connection": "close"}
            if body is None:
                connection.request("GET", path, headers=headers)
            else:
                headers["Authorization"] = f"Bearer {token}"
                headers["Content-Type"] = "application/json"
                connection.request("POST", path, json.dumps(body), headers)
            response = connection.getresponse()
            return response.status, response.read()
        finally:
            connection.close()

    def health(self, port: int) -> dict[str, Any] | None:
        try:
            status, body = self.call(port, "/health")
        except (OSError, http.client.HTTPException):
            return None
        return json.loads(body) if status == 200 else None

    def leader(self) -> int:
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            for index, port in enumerate(self.http):
                if index in self.paused:
                    continue
                health = self.health(port)
                if health and health.get("role") == 2 and not health.get("fenced"):
                    return index
            time.sleep(0.05)
        raise AssertionError("the authority elected no leader")

    def settled(self) -> int:
        """Waits until every voter reports ready at one term; answers the leader."""
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            healths = [self.health(port) or {} for port in self.http]
            if (
                all(health.get("ready") for health in healths)
                and len({health.get("term") for health in healths}) == 1
            ):
                return self.leader()
            time.sleep(0.05)
        raise AssertionError(
            f"the voters never settled on one ready term:\n{self.diagnosis()}"
        )

    def start_c(self) -> tuple[Proxy, Proxy, dict[str, Any]]:
        """Starts relay C on two proxies of the leader, `gated` (closed: 503 `not_ready`) then
        `lagging`, once every voter is ready, and answers them and C's mirror health at ready. C's
        first sync must read past `gated` to the voter. An attempt in which the voter itself refused
        through `lagging` (an election under load) tests nothing of C: it is void, and C starts again
        from an empty mirror."""
        for attempt in range(1, 4):
            leader = self.settled()
            lagging = Proxy(self.certificates, self.context, self.http[leader])
            gated = Proxy(self.certificates, self.context, self.http[leader])
            gated.closed = True
            self.upstreams["c"] = ([gated.port, lagging.port], MIRROR)
            if attempt == 1 and os.environ.get("RELAY_SERVICE_ELECTION_BEFORE_C"):
                # The probe: the leader stops past election_max and returns as C starts, so it
                # refuses (the absence rule) through C's first syncs.
                self.pause(leader)
                time.sleep(2.5)
                self.resume(leader)
            self.log("before C: " + self.diagnosis())
            if self.moves_c:
                lagging.before_file = self.move_on
            self.start_relay("c")
            mirror = self.relay_ready("c")["mirror"]
            self.log("after C: " + self.diagnosis())
            if not lagging.refused:
                return gated, lagging, mirror
            self.log(
                f"C attempt {attempt} void: the voter refused {lagging.refused} requests; {mirror}"
            )
            self.stop("relay-c")
            gated.close()
            lagging.close()
            shutil.rmtree(self.directory / "mirror-c")
            shutil.rmtree(self.directory / "relay-run-c", ignore_errors=True)
        raise AssertionError("relay C met a refusing voter in each of 3 attempts")

    def move_on(self, request: bytes) -> None:
        """The probe (RELAY_SERVICE_C_MOVES): the voter seals past a roll-up between C's layouts and
        its first file request, as a write landing there does: it writes until the leader answers that
        file 404 (its layout no longer names it), then lets the request through."""
        asked = json.loads(request)
        deadline = time.monotonic() + 60
        while time.monotonic() < deadline:
            status, _ = self.call(
                self.http[self.leader()], "/history/file", asked, MIRROR
            )
            if status == 404:
                self.log(
                    f"C's first file, {asked['name']}, is gone after {self.moved_c} writes"
                )
                return
            check(status in (200, 503), f"the leader answered {asked} with {status}")
            self.churn(3, 3 + self.moved_c)
            self.moved_c += 3
        raise AssertionError(f"the leader still names {asked}")

    def positioned(self) -> None:
        """Waits until the leader's history answers: positions are enabled and seal 0 is cut, so every
        later transaction is positioned and seals every `seal_transactions` of them, exactly."""
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            try:
                status, _ = self.call(
                    self.http[self.leader()],
                    "/history/layouts",
                    {"namespaces": NAMES},
                    MIRROR,
                )
            except (OSError, http.client.HTTPException):
                status = 0
            if status == 200:
                return
            time.sleep(0.05)
        raise AssertionError("the authority's history never answered")

    def write(self, path: str, fields: dict[str, Any]) -> dict[str, Any]:
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            if self.leading is None:
                self.leading = self.leader()
            try:
                status, body = self.call(
                    self.http[self.leading], path, CONTEXT | fields
                )
            except (OSError, http.client.HTTPException):
                status, body = 0, b""
            if status == 200:
                answer = json.loads(body)
                if path == "/open":  # the open's answer names the generation (D262)
                    self.generation = answer["generation"]
                return answer
            self.leading = None
            time.sleep(0.05)
        raise AssertionError(f"{path} was not applied")

    def churn(self, count: int, salt: int) -> None:
        for step in range(count):
            name = "d" if step % 9 == 4 else NAMES[step % 3]
            self.sequence += 1
            operations = churn_operations(name, step, salt, self.sequence)
            receipt = self.write(
                "/transactions",
                {
                    "generation": self.generation,
                    "sequence": self.sequence,
                    "namespace": name,
                    "operations": operations,
                },
            )
            check(receipt.get("status") == "applied", f"transaction refused: {receipt}")
            if self.sequence == self.idle_seal_after:
                # The probe: a pause past seal_after with two writes pending, as an election under
                # load makes; the leader's idle seal (D136) leaves the run's last write unsealed.
                time.sleep(1.5)

    def relay_ready(self, name: str) -> dict[str, Any]:
        deadline = time.monotonic() + 60
        while time.monotonic() < deadline:
            child = self.children[f"relay-{name}"]
            check(child.poll() is None, f"relay {name} exited: {child.returncode}")
            health = self.health(self.relay_ports[name])
            if health and health.get("ready") and health.get("mirror", {}).get("ready"):
                stale = sorted(key for key in health if key.startswith("disk_"))
                check(not stale, f"relay health reports unfed disk fields: {stale}")
                return health
            time.sleep(0.05)
        raise AssertionError(f"relay {name} never became ready")

    def probe(self, port: int, token: str) -> dict[str, Any]:
        result = subprocess.run(
            [
                str(self.prober),
                str(self.certificates / "ca.pem"),
                str(port),
                token,
                CONTEXT["cluster"],
                *NAMES,
            ],
            capture_output=True,
            text=True,
            timeout=60,
            check=False,
        )
        check(result.returncode == 0, f"probe of {port} failed: {result.stderr}")
        return json.loads(result.stdout)

    def direct(self, port: int, token: str) -> str:
        """The W6 body at no cursor for every name, read with this module's HTTP and DTDIST01
        parsing rather than HttpUpstream: the digest of the raw fragments' payloads."""
        names = [[name] for name in NAMES]
        status, body = self.call(
            port,
            "/distribution/session/open",
            {"profile": 1, "coding": "raw", "namespaces": names},
            token,
        )
        check(status == 200, f"session open at {port} answered {status}: {body!r}")
        session = json.loads(body)["session"]
        status, body = self.call(
            port,
            "/distribution/session/next",
            {
                "session": session,
                "namespaces": names,
                "wait_ms": 0,
                "seal": 2**64 - 1,
            },
            token,
        )
        check(status == 200, f"next at {port} answered {status}: {body[:256]!r}")
        payload = b""
        while body:  # a 96-byte header, its payload size big-endian at byte 12
            check(body[:8] == b"DTDIST01", f"next at {port}: not a fragment")
            size = int.from_bytes(body[12:16], "big")
            payload, body = payload + body[96 : 96 + size], body[96 + size :]
        check(bool(payload), f"next at {port} carried no frames")
        return hashlib.sha256(payload).hexdigest()

    @staticmethod
    def unsealed(answer: dict[str, Any]) -> dict[str, tuple[int, int]]:
        """The namespaces whose files stop short of their head: (files' last position, head). A
        write left pending by the count of `seal_transactions` seals only at the leader's idle seal
        (D136), seal_after (1 s) later."""
        reached: dict[str, int] = {}
        for file in answer["files"]:
            last = int(file["name"].rsplit("-", 1)[1])
            reached[file["namespace"]] = max(reached.get(file["namespace"], 0), last)
        return {
            name: (reached.get(name, 0), head)
            for name, head in answer["heads"].items()
            if reached.get(name, 0) != head
        }

    def converged(self, ports: dict[str, tuple[int, str]]) -> dict[str, dict[str, Any]]:
        """Probes every endpoint until all answer alike and the authority's files reach every head:
        the writes are done and sealed, so the leader's is final. A relay still syncing may collect a
        file between the probe's layouts and its read: a probe that fails counts as not yet
        converged."""
        deadline = time.monotonic() + 60
        last: dict[str, dict[str, Any]] = {}
        failed = ""
        while time.monotonic() < deadline:
            try:
                last = {name: self.probe(*where) for name, where in ports.items()}
            except AssertionError as error:
                failed = str(error)
                time.sleep(0.2)
                continue
            self.answers = last
            if not self.unsealed(last["authority"]) and all(
                answer == last["authority"] for answer in last.values()
            ):
                return last
            time.sleep(0.2)
        differing = {
            name for name, answer in last.items() if answer != last["authority"]
        }
        unsealed = self.unsealed(last["authority"]) if last else {}
        raise AssertionError(
            f"answers never converged; differing: {differing}; unsealed: {unsealed}; "
            f"last failure: {failed}"
        )

    def sealed_files(self) -> list[dict[str, Any]]:
        """The authority's files once every write is sealed: a pending write seals at the leader's idle
        seal (D136) and may roll up what a look before it saw. A probe that fails (a file rolled up
        between its layouts and its read) counts as not yet settled."""
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            try:
                answer = self.probe(self.endpoints()["authority"][0], MIRROR)
            except AssertionError:
                time.sleep(0.2)
                continue
            if not self.unsealed(answer):
                return answer["files"]
            time.sleep(0.2)
        raise AssertionError("the authority never sealed every write")

    def cut(self) -> None:
        """Writes until the authority's settled files hold a base, which only a cut makes
        (history_layout.cc), and a section, which a seal after a roll-up leaves. Whether the churn gets
        there depends on how many seals it makes: `seal_transactions` writes make one, and seal_after
        (1 s) seals what a slow write left pending. Each round adds writes, settled before the next look."""
        for attempt in range(40):
            if {"base", "section"} <= {file["kind"] for file in self.sealed_files()}:
                self.log(f"a base and a section after {attempt} more rounds")
                return
            self.churn(3, 2 + attempt)
        raise AssertionError("40 more rounds of writes made no base and section")

    def on_disk(self, name: str, answer: dict[str, Any]) -> None:
        """Each file the relay serves is its own durable copy: m-<hash of its name>, these bytes."""
        for file in answer["files"]:
            stored = (
                self.directory
                / f"mirror-{name}"
                / ("m-" + hashlib.sha256(file["name"].encode()).hexdigest()[:32])
            )
            check(stored.is_file(), f"relay {name} holds no copy of {file['name']}")
            check(
                hashlib.sha256(stored.read_bytes()).hexdigest() == file["sha"],
                f"relay {name}'s copy of {file['name']} differs",
            )

    def log(self, line: str) -> None:
        print(f"[{time.monotonic() - self.started:6.1f}s] {line}", flush=True)

    def endpoints(self) -> dict[str, tuple[int, str]]:
        return {
            "authority": (self.http[self.leader()], MIRROR),
            "a": (self.relay_ports["a"], READER),
            "b": (self.relay_ports["b"], READER),
        }

    def a3(self) -> None:
        for path in (
            "/open",
            "/close",
            "/transactions",
            "/read",
            "/result",
            "/distribution",
            "/transactions",
            "/administer",
        ):
            for name in ("a", "b"):
                status, _ = self.call(
                    self.relay_ports[name],
                    path,
                    CONTEXT | {"expected_generation": 0},
                    READER,
                )
                check(
                    status == 404,
                    f"relay {name} answered member route {path} with {status}",
                )
        self.old_paths_are_gone()

    def old_paths_are_gone(self) -> None:
        """No route carries a version prefix: the old paths are 404 on the authority and the relays."""
        routes = (
            "/open",
            "/read",
            "/history/layouts",
            "/history/file",
            "/distribution/session/open",
            "/distribution/session/next",
            "/distribution/session/close",
        )
        for who, (port, token) in self.endpoints().items():
            for prefix in ("/v1", "/v2"):
                status, _ = self.call(port, prefix + "/health")
                check(status == 404, f"{who} answered {prefix}/health with {status}")
                for route in routes:
                    status, _ = self.call(port, prefix + route, CONTEXT, token)
                    check(
                        status == 404, f"{who} answered {prefix}{route} with {status}"
                    )
            status, _ = self.call(port, "/health")
            check(status == 200, f"{who} answered /health with {status}")
        # A relay configured as a member does not start.
        bad = self.relay_configuration("a", self.http, MIRROR, voters=[{"id": 1}])
        refused = subprocess.run(
            [
                str(self.relay),
                "--config",
                str(bad),
                "--status",
                "--runtime-dir",
                str(self.directory / "relay-run-refused"),
            ],
            capture_output=True,
            timeout=30,
            check=False,
        )
        check(refused.returncode != 0, "a relay configuration with voters was accepted")
        # W8: the relay links no consensus (Itanium-mangled kronuz::consensus).
        symbols = subprocess.run(
            ["nm", str(self.relay)], capture_output=True, timeout=120, check=False
        ).stdout
        check(
            b"6kronuz9consensus" not in symbols, "detent-relay links kronuz::consensus"
        )
        self.log(
            "A3: member routes 404 on both relays; a voters configuration refused; no consensus symbols"
        )

    # A5 (D99, D101): a voter cut off from its leader refuses the history routes.
    def refuses(self, index: int, returned: float | None = None) -> dict[str, Any]:
        """Checks voter `index`, cut off from its leader, answers both history routes 503
        `not_ready` (its read lease ended) while its `/health` reports it not ready, for a
        second, and never reports ready again meanwhile. With `returned`, when it resumed from a
        stop of `election_max` or more, the second starts there and every answer must refuse,
        before its health (published every 250 ms) catches up: the leader frames queued during the
        stop arrive within ~100 ms and their grants echo answers from before the stop."""
        port = self.http[index]
        reported: dict[str, Any] | None = None
        deadline = time.monotonic() + 20
        while returned is None:
            health = self.health(port)
            if health and not health.get("ready"):
                reported, returned = health, time.monotonic()
            else:
                check(time.monotonic() < deadline, f"voter {index} stayed ready alone")
                time.sleep(0.05)
        until = returned + 1
        while time.monotonic() < until:
            health = self.health(port)
            if health and not health.get("ready"):
                reported = reported or health
            check(
                not (health and health.get("ready") and reported),
                f"voter {index}, knowing no leader, reported ready again: {health}",
            )
            for path, body in (
                ("/history/layouts", {"namespaces": NAMES}),
                ("/history/file", {"namespace": "a", "name": "absent"}),
            ):
                status, answer = self.call(port, path, body, MIRROR)
                check(
                    status == 503 and b'"not_ready"' in answer,
                    f"voter {index}, cut off, answered {path} {status}: {answer[:200]!r}",
                )
            time.sleep(0.02)
        while reported is None:
            health = self.health(port)
            if health and not health.get("ready"):
                reported = health
            else:
                check(time.monotonic() < deadline, f"voter {index} stayed ready alone")
                time.sleep(0.05)
        return reported

    def mirror(self, name: str) -> dict[str, Any]:
        deadline = time.monotonic() + 30
        while True:
            child = self.children[f"relay-{name}"]
            check(child.poll() is None, f"relay {name} exited: {child.returncode}")
            health = self.health(self.relay_ports[name])
            if health is not None:
                return dict(health["mirror"])
            check(time.monotonic() < deadline, f"relay {name} answered no health")
            time.sleep(0.05)

    def failing(self, name: str, count: int) -> dict[str, Any]:
        """Waits until relay `name` has failed `count` more syncs; answers its mirror's health."""
        target = self.mirror(name)["sync_failures"] + count
        deadline = time.monotonic() + 30
        while True:
            mirror = self.mirror(name)
            if mirror["sync_failures"] >= target:
                return mirror
            check(
                time.monotonic() < deadline,
                f"relay {name} kept syncing from a voter that knows no leader: {mirror}",
            )
            time.sleep(0.05)

    def a5(self) -> None:
        leader = self.leader()
        x, y = (leader + 1) % 3, (leader + 2) % 3
        # At D's start: x is stopped past election_max while the others seal, then is the only voter
        # running.
        stopped = time.monotonic()
        self.pause(x)
        self.churn(9, 3)
        quorum = self.health(self.http[leader]) or {}
        self.pause(y)
        self.pause(leader)
        time.sleep(max(0.0, stopped + 2.5 - time.monotonic()))
        self.resume(x)
        alone = self.refuses(x, time.monotonic())
        self.upstreams["d"] = ([self.http[x], self.http[y]], MIRROR)
        self.mirror_options["d"] = {"timeout_ms": 1000}
        self.start_relay("d")
        mirror = self.failing("d", 2)
        check(
            not mirror["ready"] and mirror["fetched_files"] == 0,
            f"relay D adopted from a voter cut off from its leader: {mirror}",
        )
        self.resume(y)  # a quorum, x and y
        self.churn(6, 4)
        self.converged(
            {
                "authority": self.endpoints()["authority"],
                "d": (self.relay_ports["d"], READER),
            }
        )
        self.resume(leader)
        self.log(
            f"A5: voter {x} back alone (applied {alone.get('applied')}, the quorum's "
            f"{quorum.get('applied')}) refused 503 from its return; relay D adopted nothing in "
            f"{mirror['sync_failures']} failed syncs, then converged"
        )
        # At D's seal: the voter D reads that does not lead is left alone.
        leading = self.leader()
        alone_index = x if leading != x else y
        others = [index for index in range(3) if index != alone_index]
        for index in others:
            self.pause(index)
        self.refuses(alone_index)
        before = self.failing("d", 1)
        after = self.failing("d", 2)
        check(
            after["syncs"] == before["syncs"],
            f"relay D synced from a voter cut off from its leader: {before} then {after}",
        )
        for index in others:
            self.resume(index)
        self.churn(6, 5)
        self.converged(
            {
                "authority": self.endpoints()["authority"],
                "d": (self.relay_ports["d"], READER),
            }
        )
        self.log(
            f"A5: voter {alone_index} at D's seal and alone refused 503; relay D synced nothing, then "
            f"converged"
        )


def converged_probe() -> int:
    """The wait behind the check "the layouts reach only", on job 261202-005355-e8a152's answer: every endpoint agreed while
    c's files stopped at 12 below its head 13 (an idle seal in an election had split a triple), then
    the idle seal added c's section 13-13. converged() must return the sealed answer."""
    run = Run.__new__(Run)
    run.answers = {}
    layouts = {
        "a": "8 9-10 11-12 13-13",
        "b": "5 6-6 7-7 8-8 9-9",
        "c": "6 7-8 9-10 11-12",
        "d": "1 2-2 3-3 4-4",
    }
    files = [
        {
            "namespace": name,
            "kind": "block" if "-" in at else "base",
            "name": f"{'block' if '-' in at else 'base'}-{name}-incarnation-{at}",
        }
        for name, ats in layouts.items()
        for at in ats.split()
    ]
    heads = {"a": 13, "b": 9, "c": 13, "d": 4}
    section = {
        "namespace": "c",
        "kind": "section",
        "name": "seal-36/block-c-incarnation-13-13",
    }
    rounds = iter(
        [{"files": files, "heads": heads}, {"files": files + [section], "heads": heads}]
    )
    answer: dict[str, Any] = {}

    def probe(port: int, _: str) -> dict[str, Any]:
        nonlocal answer
        if port == 0:
            answer = next(rounds)
        return answer

    run.probe = probe  # type: ignore[method-assign]
    first = run.converged(
        {"authority": (0, MIRROR), "a": (1, READER), "b": (2, READER), "c": (3, READER)}
    )
    kinds = {file["kind"] for file in first["authority"]["files"]}
    check(
        kinds == {"base", "block", "section"},
        f"converged on e8a152's unsealed answer: {kinds}",
    )
    print(
        "converged: e8a152's answer, c's files at 12 below its head 13, waited for the idle seal"
    )
    return 0


def main() -> int:
    if os.environ.get("RELAY_SERVICE_CONVERGED_PROBE"):
        return converged_probe()
    if churn_changes_every_write():
        return 1
    run = Run(*(Path(argument).resolve() for argument in sys.argv[1:5]))
    try:
        run.voters()
        run.leader()
        run.positioned()
        run.write("/open", {"expected_generation": 0, "nonce": "6e" + "00" * 15})
        run.churn(12, 0)  # history before any relay
        run.upstreams = {
            "a": (run.http, MIRROR),
            "b": ([run.relay_ports["a"]], READER),
        }
        for name in ("a", "b"):
            run.start_relay(name)
        for name in ("a", "b"):
            run.relay_ready(name)
        # Relay C reads `gated` until `lagging` has answered C an older seal, then `lagging`.
        gated, lagging, mirror = run.start_c()
        check(
            mirror["sync_failures"] == 0,
            f"relay C failed a sync on a source that refused: {mirror}",
        )
        if run.moves_c:
            check(run.moved_c, "relay C's first file never moved")
            run.log(f"C synced past its file moving: {mirror}")
            return 0
        run.churn(27, 1)  # history the relays follow live
        run.cut()
        run.log("writes done")
        first = run.converged(run.endpoints() | {"c": (run.relay_ports["c"], READER)})
        kinds = {file["kind"] for file in first["authority"]["files"]}
        check(kinds == {"base", "block", "section"}, f"the layouts reach only {kinds}")
        for name in ("a", "b"):
            run.on_disk(name, first[name])
        # The comparison holds frames: every name reached, the answers at R = 0 and at the head
        # differ, and the answer at no cursor read without HttpUpstream is the probe's everywhere.
        heads = first["authority"]["heads"]
        check(
            sorted(heads) == NAMES and all(at > 0 for at in heads.values()),
            f"the authority's answers reach heads {heads}",
        )
        frames = first["authority"]["frames"]
        for name, at in heads.items():
            check(
                frames[f"raw {name} 0"] != frames[f"raw {name} {at}"],
                f"{name}'s answers at 0 and at its head are alike",
            )
        for name, where in run.endpoints().items():
            check(
                run.direct(*where) == frames["raw *"],
                f"{name}'s answer at no cursor differs from the probe's",
            )
        answers = len(frames)
        run.log(
            f"A1: {len(first['authority']['files'])} files ({sorted(kinds)}) and {answers} W5/W6 answers "
            f"byte-identical at the authority, A and B, the answer at no cursor also read directly; "
            f"heads {heads}"
        )
        # W5's session contract: a next on a busy session (409 session_busy) is asked again.
        proxy = Proxy(run.certificates, run.context, run.http[run.leader()], busy=True)
        try:
            via = run.probe(proxy.port, MIRROR)
        finally:
            proxy.close()
        check(
            via == first["authority"],
            "the probe through busy nexts answered differently",
        )
        check(proxy.busy > 0, "the proxy answered no next busy")
        run.log(
            f"W5: {proxy.busy} nexts answered 409 session_busy; the reader asked again, answers unchanged"
        )
        # At rest each relay waits on its upstream: no sync in 2 s, where every 100 ms polled 20.
        rested = {name: run.mirror(name)["syncs"] for name in ("a", "b", "c")}
        time.sleep(2)
        for name, syncs in rested.items():
            check(
                run.mirror(name)["syncs"] - syncs <= 1,
                f"relay {name} synced at rest: {syncs} then {run.mirror(name)}",
            )
        run.log("idle: relays A, B and C made no sync in 2 s at rest")
        # Relay C is at the authority's seal; its only open upstream now answers an older one, and
        # a write wakes C to read it.
        lagging.lagging = True
        run.churn(1, 6)
        deadline = time.monotonic() + 30
        while not lagging.stale and time.monotonic() < deadline:
            time.sleep(0.05)
        check(lagging.stale > 0, "relay C never asked the lagging voter")
        gated.closed = False
        # A and B as they stop, past the write that woke C and its seal (seal_after, 1 s, later).
        settled = run.converged(run.endpoints())
        held = {file["name"] for file in settled["authority"]["files"]}
        run.stop("relay-b")
        run.stop("relay-a")
        run.start_relay("a")
        run.start_relay("b")
        restarted = {name: run.relay_ready(name)["mirror"] for name in ("a", "b")}
        for name, mirror in restarted.items():
            check(
                mirror["fetched_files"] == 0 and mirror["reused_files"] > 0,
                f"relay {name} fetched again after a restart: {mirror}",
            )
        again = {name: run.probe(*where) for name, where in run.endpoints().items()}
        for name in ("a", "b"):
            check(
                again[name] == settled[name],
                f"relay {name} answers differently after a restart",
            )
        # The next seals: the restarted relays follow them again, and C moves off its lagging voter.
        run.churn(12, 2)
        later = run.converged(run.endpoints() | {"c": (run.relay_ports["c"], READER)})
        lagging.close()
        gated.close()
        run.log(
            f"D9: relay C refused {lagging.stale} older layouts answers and followed the current voter"
        )
        new = {file["name"] for file in later["authority"]["files"]} - held
        check(bool(new), "the later writes sealed no new file")
        for name in ("a", "b"):
            run.on_disk(name, later[name])
        run.log(
            f"A2: after a restart A and B fetched 0 files, reused {restarted['a']['reused_files']} and "
            f"{restarted['b']['reused_files']}, answered unchanged; then followed {len(new)} new files"
        )
        run.a3()
        run.a5()
        return 0
    except BaseException:
        print(run.diagnosis(), flush=True)
        for log in sorted(run.directory.glob("*.log")):
            print(
                f"--- {log.name}\n{log.read_text(errors='replace')[-3000:]}", flush=True
            )
        raise
    finally:
        for name in list(run.children):
            try:
                run.stop(name)
            except AssertionError:
                pass
        shutil.rmtree(run.directory, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
