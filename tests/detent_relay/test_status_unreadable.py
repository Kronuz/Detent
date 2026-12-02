"""--status reads only the main file: an operator who cannot read the secrets file or the TLS key can probe.

    test_status_unreadable.py DETENT-AUTHORITY DETENT-RELAY CERTIFICATES

A single-voter authority with publisher TLS runs, and a relay that mirrors it. With each daemon's secrets
file and TLS key at mode 0000 (what a caller meets on the service account's 0600 files), its --status must
exit 0 and report the running pid, and again once they are restored; and --status on an invalid main file (an
unknown field, a relay with voters) must still refuse, so it validates the whole main file without them. Root
reads a 0000 file, so it does not run as root.
"""

from __future__ import annotations

import json
import os
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
from ports import lease_ports

CONTEXT = {
    "cluster": "63" + "00" * 15,
    "group": "67" + "00" * 15,
    "epoch": "65" + "00" * 15,
}
TOKEN = "0123456789abcdef0123456789abcdef"


def check(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def write(path: Path, value: dict, mode: int) -> Path:
    path.write_text(json.dumps(value))
    path.chmod(mode)
    return path


def key(certificates: Path, path: Path) -> Path:
    shutil.copyfile(certificates / "one.key", path)
    path.chmod(0o600)
    return path


def status(command: list[str]) -> tuple[int, str]:
    done = subprocess.run(
        command, capture_output=True, text=True, timeout=30, check=False
    )
    return done.returncode, (done.stdout + done.stderr).strip()


def answered(command: list[str], daemon: subprocess.Popen[bytes], log: Path) -> None:
    """Waits until --status answers with the running pid."""
    deadline = time.monotonic() + 60
    while True:
        code, text = status(command)
        if code == 0 and f"running (pid {daemon.pid})" in text:
            return
        check(
            daemon.poll() is None,
            f"{command[0]} exited {daemon.returncode}: {log.read_text(errors='replace')[-600:]}",
        )
        check(
            time.monotonic() < deadline,
            f"{command[0]} --status never answered: {code} {text[-300:]}",
        )
        time.sleep(0.2)


def invalid_copy(command: list[str], extra: dict) -> list[str]:
    """The command on a copy of its main file with `extra` added: an invalid file beside the real one."""
    index = command.index("--config") + 1
    config = Path(command[index])
    bad = config.with_name("invalid-" + config.name)
    write(bad, json.loads(config.read_text()) | extra, 0o644)
    return [*command[:index], str(bad), *command[index + 1 :]]


def unreadable(
    name: str,
    command: list[str],
    daemon: subprocess.Popen[bytes],
    files: list[Path],
    invalid: dict,
) -> None:
    refused = invalid_copy(command, invalid)
    for path in files:
        path.chmod(0o000)
    try:
        code, text = status(command)
        bad_code, bad_text = status(refused)
    finally:
        for path in files:
            path.chmod(0o600)
    check(
        code == 0 and f"running (pid {daemon.pid})" in text,
        f"{name} --status with its secrets file and TLS key unreadable: exit {code}: {text[-300:]}",
    )
    check(
        bad_code != 0 and "running" not in bad_text,
        f"{name} --status accepted an invalid main file with its secrets file and TLS key unreadable: exit {bad_code}: {bad_text[-300:]}",
    )
    code, text = status(command)
    check(code == 0, f"{name} --status with them restored: exit {code}: {text[-300:]}")
    print(f"{name} --status answers, and refuses an invalid main file, with its secrets file and TLS key unreadable")


def main() -> int:
    authority_binary, relay_binary, certificates = (
        Path(a).resolve() for a in sys.argv[1:4]
    )
    check(os.geteuid() != 0, "root reads a 0000 file: run as another user")
    directory = Path.cwd() / f"status-unreadable-{os.getpid()}"
    shutil.rmtree(directory, ignore_errors=True)
    directory.mkdir(parents=True)
    daemons: list[subprocess.Popen[bytes]] = []
    try:
        authority_key = key(certificates, directory / "authority.key")
        authority_secrets = write(
            directory / "authority-secrets.json",
            {
                "credentials": [
                    {"token": TOKEN, "producer": "writer", "namespaces": ["*"]}
                ]
            },
            0o600,
        )
        authority_config = write(
            directory / "detent-authority.json",
            CONTEXT
            | {
                "directory": "state",
                "secrets": authority_secrets.name,
                "publisher_bind": "127.0.0.1",
                "publisher_name": "localhost",
                "publisher_tls": {
                    "certificate": str(certificates / "one.pem"),
                    "key": str(authority_key),
                    "ca": str(certificates / "ca.pem"),
                },
            },
            0o644,
        )
        authority_port, relay_port = lease_ports(2)
        authority_run = directory / "authority-run"
        authority_log = directory / "authority.log"
        authority = subprocess.Popen(
            [
                str(authority_binary),
                "--config",
                str(authority_config),
                "--port",
                str(authority_port),
                "--runtime-dir",
                str(authority_run),
                "--reactors",
                "1",
            ],
            stdout=authority_log.open("wb"),
            stderr=subprocess.STDOUT,
        )
        daemons.append(authority)
        authority_status = [
            str(authority_binary),
            "--status",
            "--config",
            str(authority_config),
            "--port",
            str(authority_port),
            "--runtime-dir",
            str(authority_run),
        ]
        answered(authority_status, authority, authority_log)
        unreadable(
            "authority",
            authority_status,
            authority,
            [authority_secrets, authority_key],
            {"misspelled_field": 1},
        )

        relay_key = key(certificates, directory / "relay.key")
        relay_secrets = write(
            directory / "relay-secrets.json",
            {
                "upstream_token": TOKEN,
                "credentials": [
                    {"token": "cd" * 16, "principal": "reader", "namespaces": ["*"]}
                ],
            },
            0o600,
        )
        relay_config = write(
            directory / "detent-relay.json",
            {
                "address": "127.0.0.1",
                "port": relay_port,
                "hostname": "localhost",
                "secrets": relay_secrets.name,
                "certificate": str(certificates / "one.pem"),
                "private_key": str(relay_key),
                "ca": str(certificates / "ca.pem"),
                "mirror": {
                    "directory": "mirror",
                    "cluster": CONTEXT["cluster"],
                    "namespaces": ["app"],
                    "upstreams": [{"address": "127.0.0.1", "port": authority_port}],
                },
            },
            0o644,
        )
        relay_run = directory / "relay-run"
        relay_log = directory / "relay.log"
        relay = subprocess.Popen(
            [
                str(relay_binary),
                "--config",
                str(relay_config),
                "--runtime-dir",
                str(relay_run),
            ],
            stdout=relay_log.open("wb"),
            stderr=subprocess.STDOUT,
        )
        daemons.append(relay)
        relay_status = [
            str(relay_binary),
            "--status",
            "--config",
            str(relay_config),
            "--runtime-dir",
            str(relay_run),
        ]
        answered(relay_status, relay, relay_log)
        unreadable(
            "relay",
            relay_status,
            relay,
            [relay_secrets, relay_key],
            {"voters": [{"id": 1}]},
        )
    finally:
        for daemon in reversed(daemons):
            if daemon.poll() is None:
                daemon.send_signal(signal.SIGTERM)
                try:
                    daemon.wait(30)
                except subprocess.TimeoutExpired:
                    daemon.kill()
                    daemon.wait()
        for path in directory.rglob("*"):
            if path.is_file() and not path.is_symlink():
                path.chmod(0o600)
    shutil.rmtree(directory, ignore_errors=True)
    print(
        "status unreadable: authority and relay probe without their secrets file or TLS key"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
