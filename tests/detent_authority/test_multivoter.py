"""Real HTTPS authority failover with three independent daemon processes."""

from __future__ import annotations

import hashlib
import http.client
import json
import os
import re
import shutil
import ssl
import subprocess
import sys
import time
from collections.abc import Callable
from pathlib import Path
from typing import Any, BinaryIO

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
import readiness_load
from ports import lease_ports

# The authority's floor for consensus_limits.log_entries; a checkpoint falls due every half of it.
LOG_ENTRIES = 64
TOKEN = "0123456789abcdef0123456789abcdef"
CONTEXT = {
    "cluster": "63" + "00" * 15,
    "group": "67" + "00" * 15,
    "epoch": "65" + "00" * 15,
}


def digest(fields: dict[str, Any]) -> str:
    """/result's digest of the transaction `request` sent with FIELDS: the SHA-256 of its body."""
    return hashlib.sha256(json.dumps(CONTEXT | fields).encode()).hexdigest()


def private_authority(path: Path, configuration: dict[str, Any]) -> Path:
    """The authority's detent-authority.json beside its one private secrets file (`secrets`, by path)."""
    secrets = path.with_name(f"{path.stem}-secrets.json")
    secrets.write_text(json.dumps({"credentials": configuration["credentials"]}))
    secrets.chmod(0o600)
    main = {k: v for k, v in configuration.items() if k != "credentials"}
    path.write_text(json.dumps(main | {"secrets": secrets.name}))
    path.chmod(0o600)
    return path


def request(
    port: int,
    context: ssl.SSLContext,
    path: str,
    fields: dict[str, Any] | None = None,
    timeout: float = 2,
    token: str = TOKEN,
) -> tuple[int, dict[str, Any]]:
    connection = http.client.HTTPSConnection(
        "localhost", port, timeout=timeout, context=context
    )
    try:
        if fields is None:
            connection.request("GET", path, headers={"Connection": "close"})
        else:
            connection.request(
                "POST",
                path,
                json.dumps(CONTEXT | fields),
                {"Authorization": f"Bearer {token}", "Connection": "close"},
            )
        response = connection.getresponse()
        return response.status, json.loads(response.read())
    finally:
        connection.close()


def settled(
    send: Callable[[], tuple[int, dict[str, Any]]], what: str
) -> dict[str, Any]:
    """Repeats `send` until it answers 200, for at most 10 s. A transport error leaves the
    outcome unknown: the retry carries the same nonce or producer sequence, which the
    authority reconciles."""
    deadline = time.monotonic() + 10
    answers: list[tuple[int, str]] = []
    while time.monotonic() < deadline:
        try:
            status, body = send()
        except (OSError, http.client.HTTPException):
            status, body = 0, {}
        if status == 200:
            return body
        answers.append((status, str(body)[:80]))
        time.sleep(0.02)
    raise AssertionError(
        f"request failed: {what}: {len(answers)} refusals, last {answers[-3:]}"
    )


def check_settled_failure() -> None:
    """A read aimed at a port nobody serves exhausts `settled`; its failure names the refusals."""
    (port,) = lease_ports(1)
    context = ssl.create_default_context()
    try:
        settled(
            lambda: request(port, context, "/read", {"namespace": "ns", "keys": []}),
            "/read",
        )
    except AssertionError as error:
        message = str(error)
        count = re.search(r"(\d+) refusals, last \[(.*)\]$", message)
        assert count and int(count.group(1)) > 3, f"FAIL: no refusal count: {message}"
        assert count.group(2).count("(0, '{}')") == 3, f"FAIL: last three: {message}"
        print("settled failure names its refusals:", message)
        return
    raise AssertionError("FAIL: settled answered a read nobody serves")


def main() -> None:
    if "--settled-failure" in sys.argv[1:]:
        check_settled_failure()
        return
    binary = Path(sys.argv[1]).resolve()
    certificates = Path(sys.argv[2]).resolve()
    load = "--load" in sys.argv[3:]
    snapshots = "--snapshots" in sys.argv[3:]
    directory = Path.cwd() / ".scratch" / f"authority-multivoter-{os.getpid()}"
    directory.mkdir(parents=True)
    ports = lease_ports(6)
    names = ["one", "two", "three"]
    voters = []
    for index, name in enumerate(names):
        pin = (certificates / f"{name}.spki").read_text().strip()
        voters.append(
            {
                "id": index + 1,
                "host": "127.0.0.1",
                "port": ports[index],
                "spki_sha256": pin,
            }
        )
    for index, name in enumerate(names):
        tls = {
            "certificate": str(certificates / f"{name}.pem"),
            "key": str(certificates / f"{name}.key"),
            "ca": str(certificates / "ca.pem"),
        }
        configuration: dict[str, Any] = CONTEXT | {
            "node": index + 1,
            "voters": voters,
            "directory": str(directory / f"state-{index}"),
            "peer_tls": tls,
            "publisher_tls": tls,
            "publisher_bind": "0.0.0.0",
            "publisher_name": "localhost",
            "credentials": [
                {"token": TOKEN, "producer": "writer", "namespaces": ["ns"]}
            ],
        }
        if snapshots:
            configuration["consensus_limits"] = {"log_entries": LOG_ENTRIES}
        if load:
            configuration["credentials"].extend(readiness_load.credentials())
        if sys.platform.startswith("linux"):
            configuration["storage_backend"] = "native"
        private_authority(directory / f"node-{index}.json", configuration)
    children: dict[int, subprocess.Popen[bytes]] = {}
    logs: list[BinaryIO] = []
    context = ssl.create_default_context(cafile=str(certificates / "ca.pem"))

    def start(index: int) -> None:
        log = (directory / f"node-{index}.log").open("ab")
        logs.append(log)
        children[index] = subprocess.Popen(
            [
                str(binary),
                "--config",
                str(directory / f"node-{index}.json"),
                "--port",
                str(ports[index + 3]),
                "--runtime-dir",
                str(directory / f"runtime-{index}"),
            ],
            stdout=log,
            stderr=subprocess.STDOUT,
        )

    def await_startup() -> None:
        pending = set(children)
        deadline = time.monotonic() + 10
        while pending and time.monotonic() < deadline:
            for index in tuple(pending):
                assert children[index].poll() is None, f"node {index} exited at startup"
                try:
                    request(ports[index + 3], context, "/health")
                    pending.remove(index)
                except (OSError, http.client.HTTPException):
                    pass
            if pending:
                time.sleep(0.02)
        assert not pending, f"nodes did not start: {sorted(pending)}"

    def leader() -> int:
        deadline = time.monotonic() + 10
        observed: dict[int, Any] = {}
        while time.monotonic() < deadline:
            for index, child in children.items():
                if child.poll() is not None:
                    continue
                try:
                    status, body = request(ports[index + 3], context, "/health")
                    if sys.platform.startswith("linux"):
                        assert body.get("io_native_available") is True, body
                        assert body.get("storage_async") is True, body
                    observed[index] = body
                    if (
                        status == 200
                        and body.get("role") == 2
                        and not body.get("fenced")
                    ):
                        return index
                except (OSError, http.client.HTTPException) as error:
                    observed[index] = str(error)
            time.sleep(0.02)
        raise AssertionError(
            f"three-process authority did not elect an available leader: {observed}"
        )

    def successful(path: str, fields: dict[str, Any]) -> tuple[int, dict[str, Any]]:
        index = 0

        def send() -> tuple[int, dict[str, Any]]:
            nonlocal index
            index = leader()
            return request(ports[index + 3], context, path, fields)

        body = settled(send, path)
        return index, body

    try:
        for index in range(3):
            start(index)
        await_startup()
        # The open's answer names the session's generation (D262).
        generation = successful(
            "/open", {"expected_generation": 0, "nonce": "6e" + "00" * 15}
        )[1]["generation"]
        status = subprocess.run(
            [
                str(binary),
                "--status",
                "--config",
                str(directory / "node-0.json"),
                "--port",
                str(ports[3]),
                "--runtime-dir",
                str(directory / "runtime-0"),
            ],
            capture_output=True,
            text=True,
            timeout=5,
            check=False,
        )
        assert status.returncode == 0 and "durable_fixed_voters" in status.stdout, (
            status.stdout + status.stderr
        )
        transaction = {
            "generation": generation,
            "sequence": 1,
            "namespace": "ns",
            "operations": [
                {
                    "key": "ns:key",
                    "value": {"default": 10},
                    "expected_revision": 0,
                    "absent_namespace_revision": 0,
                }
            ],
        }
        index, receipt = successful("/transactions", transaction)
        _, duplicate = successful("/transactions", transaction)
        assert receipt == duplicate, "retry changed the durable receipt"
        lost_transaction = {
            "generation": generation,
            "sequence": 2,
            "namespace": "ns",
            "operations": [
                {
                    "key": "ns:key",
                    "value": {"default": 20},
                    "expected_revision": 1,
                }
            ],
        }
        index = leader()
        lost = http.client.HTTPSConnection(
            "localhost", ports[index + 3], timeout=2, context=context
        )
        try:
            lost.request(
                "POST",
                "/transactions",
                json.dumps(CONTEXT | lost_transaction),
                {"Authorization": f"Bearer {TOKEN}"},
            )
            deadline = time.monotonic() + 5
            while time.monotonic() < deadline:
                _, observed = successful(
                    "/read", {"namespace": "ns", "keys": ["ns:key"]}
                )
                if observed["key_revisions"]["ns:key"] == 2:
                    break
                time.sleep(0.02)
            else:
                # A leader deposed before replicating drops the write: unless its reply says
                # committed, the outcome is unknown and the same-sequence retry below settles it.
                try:
                    status = lost.getresponse().status
                except (OSError, http.client.HTTPException):
                    status = 0
                if status == 200:
                    _, observed = successful(
                        "/read", {"namespace": "ns", "keys": ["ns:key"]}
                    )
                    assert observed["key_revisions"]["ns:key"] == 2, observed
                print(
                    f"lost transaction unsettled after 5 s (reply {status})",
                    file=sys.stderr,
                )
        finally:
            # Deliberately discard the original HTTP response without reading it.
            lost.close()
        _, retried = successful("/transactions", lost_transaction)
        assert retried["revision"] == 2, "lost response retry applied a second mutation"
        children[index].kill()
        children[index].wait(timeout=5)
        _, recovered = successful("/read", {"namespace": "ns", "keys": ["ns:key"]})
        assert recovered["key_revisions"]["ns:key"] == 2
        start(index)
        deadline = time.monotonic() + 10
        while time.monotonic() < deadline:
            try:
                _, health = request(ports[index + 3], context, "/health")
                if health.get("revision") == 2 and health.get("peer_admitted", 0) >= 4:
                    break
            except (OSError, http.client.HTTPException):
                pass
            time.sleep(0.02)
        else:
            raise AssertionError("restarted voter did not recover and reconnect")

        if snapshots:
            snapshot_leader = leader()
            lagging = next(index for index in range(3) if index != snapshot_leader)
            offline_commit = request(ports[lagging + 3], context, "/health")[1][
                "committed"
            ]
            children[lagging].kill()
            children[lagging].wait(timeout=5)
            # Write until both survivors checkpoint past the lagging voter's commit, so it can only
            # catch up by a snapshot; the 98-write cap and 15 s after it bound the wait.
            surviving = [index for index in range(3) if children[index].poll() is None]
            last_receipt: dict[str, Any] = {}
            checkpoints: list[dict[str, Any]] = []
            last = 2
            deadline = time.monotonic() + 15
            while True:
                if last >= 2 + LOG_ENTRIES // 2:
                    try:
                        checkpoints = [
                            request(ports[index + 3], context, "/health")[1]
                            for index in surviving
                        ]
                    except (OSError, http.client.HTTPException) as error:
                        checkpoints = [{"error": str(error)}]
                    if all(
                        health.get("checkpoint_published_boundary", 0) > offline_commit
                        for health in checkpoints
                    ):
                        break
                if last < 100:
                    last += 1
                    last_transaction = {
                        "generation": generation,
                        "sequence": last,
                        "namespace": "ns",
                        "operations": [
                            {
                                "key": "ns:key",
                                "value": {"default": last},
                                "expected_revision": last - 1,
                            }
                        ],
                    }
                    _, last_receipt = successful("/transactions", last_transaction)
                    assert last_receipt["revision"] == last
                    deadline = time.monotonic() + 15
                else:
                    assert time.monotonic() < deadline, checkpoints
                    time.sleep(0.3)
            start(lagging)
            deadline = time.monotonic() + 20
            while True:
                try:
                    health = request(ports[lagging + 3], context, "/health")[1]
                    if (
                        health.get("revision") == last
                        and health.get("checkpoint_published_boundary", 0)
                        > offline_commit
                    ):
                        break
                except (OSError, http.client.HTTPException):
                    pass
                assert time.monotonic() < deadline, (
                    "lagging voter did not install nonempty snapshot"
                )
                time.sleep(0.3)
            _, replayed = successful(
                "/result",
                {
                    "generation": generation,
                    "sequence": last,
                    "digest": digest(last_transaction),
                },
            )
            assert replayed == last_receipt
            _, read = successful("/read", {"namespace": "ns", "keys": ["ns:key"]})
            assert read["key_revisions"]["ns:key"] == last

            continuation = {
                "generation": generation,
                "sequence": last + 1,
                "namespace": "ns",
                "operations": [
                    {
                        "key": "ns:key",
                        "value": {"default": last + 1},
                        "expected_revision": last,
                    }
                ],
            }
            _, continued = successful("/transactions", continuation)
            assert continued["revision"] == last + 1
            replaced = leader()
            children[replaced].kill()
            children[replaced].wait(timeout=5)
            _, after_election = successful(
                "/read", {"namespace": "ns", "keys": ["ns:key"]}
            )
            assert after_election["key_revisions"]["ns:key"] == last + 1
            _, retained = successful(
                "/result",
                {
                    "generation": generation,
                    "sequence": last + 1,
                    "digest": digest(continuation),
                },
            )
            assert retained == continued
            start(replaced)
            print(
                json.dumps(
                    {
                        "phase": "snapshot_catchup",
                        "writes": last - 2,
                        "survivors": checkpoints,
                        "lagging": health,
                    }
                ),
                flush=True,
            )
        if load:
            load_leader = leader()

            def pressure_request(
                path: str, fields: dict[str, Any], token: str
            ) -> tuple[int, dict[str, Any]]:
                return request(
                    ports[load_leader + 3],
                    context,
                    path,
                    fields,
                    timeout=8,
                    token=token,
                )

            receipts = readiness_load.run_pressure(pressure_request)
            assert receipts, "pressure fixture did not acknowledge any writes"
            time.sleep(0.3)
            original_health = readiness_load.assert_drained(
                lambda: request(ports[load_leader + 3], context, "/health")[1]
            )
            print(
                json.dumps(
                    {"phase": "pressure_owner_health", "health": original_health}
                ),
                flush=True,
            )
            children[load_leader].kill()
            children[load_leader].wait(timeout=5)
            load_leader = leader()

            def recovered_request(
                path: str, fields: dict[str, Any], token: str
            ) -> tuple[int, dict[str, Any]]:
                deadline = time.monotonic() + 20
                while True:
                    candidate = leader()
                    code, reply = request(
                        ports[candidate + 3],
                        context,
                        path,
                        fields,
                        timeout=8,
                        token=token,
                    )
                    if code != 503 or time.monotonic() >= deadline:
                        return code, reply
                    time.sleep(0.02)

            readiness_load.verify_receipts(recovered_request, receipts, digest)
            start(
                next(index for index in range(3) if children[index].poll() is not None)
            )
            time.sleep(0.3)
            sampled = readiness_load.assert_drained(
                lambda: request(ports[load_leader + 3], context, "/health")[1]
            )
            print(
                json.dumps({"phase": "post_pressure_health", "health": sampled}),
                flush=True,
            )

        # Retain the elected leader but remove both quorum partners. A cached
        # local value must not escape as a successful strong read.
        survivor = leader()
        for peer, child in children.items():
            if peer != survivor:
                child.kill()
                child.wait(timeout=5)
        began = time.monotonic()
        code, failure = request(
            ports[survivor + 3],
            context,
            "/read",
            {"namespace": "ns", "keys": ["ns:key"]},
            timeout=8,
        )
        elapsed = time.monotonic() - began
        assert code == 503 and elapsed < 7, (code, failure, elapsed)
        print(
            "Three HTTPS daemons: durable receipt, lost reply, leader kill, restart and bounded no-quorum read passed"
        )
    except BaseException:
        for log in directory.glob("*.log"):
            print(log.name, log.read_text(), file=sys.stderr)
        raise
    finally:
        for child in children.values():
            if child.poll() is None:
                child.terminate()
        for child in children.values():
            try:
                child.wait(timeout=5)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait(timeout=5)
        for log in logs:
            log.close()
        shutil.rmtree(directory)


if __name__ == "__main__":
    main()
