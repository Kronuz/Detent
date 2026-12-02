"""A fixed three-voter node started alone: --daemonize returns promptly, --status reports not ready.

A one-member voter set is refused at load, so no configured node is a lone quorum with peers;
if that changes, the lone-quorum wait in detent-authority needs its own test here.
"""

from __future__ import annotations

import hashlib
import json
import os
import re
import shutil
import signal
import ssl
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
from ports import lease_ports  # noqa: E402


def private_authority(path: Path, configuration: dict[str, Any]) -> Path:
    """The authority's detent-authority.json beside its one private secrets file (`secrets`, by path)."""
    secrets = path.with_name(f"{path.stem}-secrets.json")
    secrets.write_text(json.dumps({"credentials": configuration["credentials"]}))
    secrets.chmod(0o600)
    main = {k: v for k, v in configuration.items() if k != "credentials"}
    path.write_text(json.dumps(main | {"secrets": secrets.name}))
    path.chmod(0o600)
    return path


def main() -> None:
    binary = Path(sys.argv[1]).resolve()
    certificates = Path(sys.argv[2]).resolve()
    directory = Path.cwd() / ".scratch" / f"authority-alone-{os.getpid()}"
    directory.mkdir(parents=True)
    ports = lease_ports(4)
    voters = []
    for index, name in enumerate(["one", "two", "three"]):
        der = ssl.PEM_cert_to_DER_cert((certificates / f"{name}.pem").read_text())
        voters.append(
            {
                "id": index + 1,
                "host": "127.0.0.1",
                "port": ports[index],
                "certificate_sha256": hashlib.sha256(der).hexdigest(),
            }
        )
    tls = {
        "certificate": str(certificates / "one.pem"),
        "key": str(certificates / "one.key"),
        "ca": str(certificates / "ca.pem"),
    }
    configuration = {
        "cluster": "63" + "00" * 15,
        "group": "67" + "00" * 15,
        "epoch": "65" + "00" * 15,
        "node": 1,
        "voters": voters,
        "directory": str(directory / "state"),
        "peer_tls": tls,
        "publisher_tls": tls,
        "publisher_bind": "127.0.0.1",
        "publisher_name": "localhost",
        "credentials": [
            {"token": "0123456789abcdef0123456789abcdef", "producer": "writer", "namespaces": ["ns"]}
        ],
    }
    if sys.platform.startswith("linux"):
        configuration["storage_backend"] = "native"
    path = private_authority(directory / "node.json", configuration)
    common = [
        str(binary),
        "--config",
        str(path),
        "--port",
        str(ports[3]),
        "--runtime-dir",
        str(directory / "runtime"),
    ]
    single = private_authority(directory / "single.json", configuration | {"voters": voters[:1]})
    refused = subprocess.run(
        [*common[:1], "--config", str(single), "--port", "0", "--runtime-dir", str(directory / "single")],
        capture_output=True,
        text=True,
        timeout=25,
    )
    assert refused.returncode != 0 and "fixed voter count" in refused.stderr, (refused.returncode, refused.stdout, refused.stderr)
    daemon = 0
    try:
        started = time.monotonic()
        result = subprocess.run(
            [*common, "--daemonize"], capture_output=True, text=True, timeout=25
        )
        elapsed = time.monotonic() - started
        assert result.returncode == 0, (result.returncode, result.stdout, result.stderr)
        assert elapsed < 10, f"--daemonize of a lone voter took {elapsed:.1f} s"
        status = subprocess.run(
            [*common, "--status"], capture_output=True, text=True, timeout=25
        )
        print(status.stdout.strip())
        assert status.returncode == 0, (status.stdout, status.stderr)
        match = re.search(r"running \(pid (\d+)\)", status.stdout)
        assert match, status.stdout
        daemon = int(match.group(1))
        assert '"ready":false' in status.stdout, status.stdout
        print(f"lone voter: --daemonize returned in {elapsed:.2f} s, --status ready:false")
    finally:
        if daemon:
            os.kill(daemon, signal.SIGTERM)
            deadline = time.monotonic() + 10
            while time.monotonic() < deadline:
                try:
                    os.kill(daemon, 0)
                except ProcessLookupError:
                    break
                time.sleep(0.05)
            else:
                os.kill(daemon, signal.SIGKILL)
        shutil.rmtree(directory, ignore_errors=True)


if __name__ == "__main__":
    main()
