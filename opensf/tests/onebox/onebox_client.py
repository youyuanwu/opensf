"""CLI and process checks for live onebox tests."""

import csv
import json
import os
from pathlib import Path
import subprocess
import time

from onebox_fixture import BUILD, ROOT

CLI = BUILD / "bin/sfctl"


class FabricError(RuntimeError):
    def __init__(self, hresult, message):
        self.hresult = hresult
        super().__init__(f"0x{hresult:08X}: {message}")


class NamingClient:
    def __init__(self, directory=None, thumbprint=None, gateway_thumbprint=None, *, gateway=None):
        self.options = ["--gateway", gateway] if gateway else []
        self.ssc = directory is not None
        if self.ssc != (thumbprint is not None) or self.ssc != (gateway_thumbprint is not None):
            raise ValueError("Supply all three certificate options or none")
        if self.ssc:
            self.options.extend(["--identity", directory, "--client-thumbprint", thumbprint,
                                 "--gateway-thumbprint", gateway_thumbprint])

    def _invoke(self, operation, name):
        result = subprocess.run([CLI, "name", operation, name, *self.options],
                                env={**os.environ, "OPENSF_FABRIC_CLIENT_USE_SSC_TLS": "true" if self.ssc else "false"},
                                text=True, capture_output=True, timeout=45)
        if result.returncode not in (0, 1) or not result.stdout:
            result.check_returncode()
        response = json.loads(result.stdout)
        if response["hresult"]:
            raise FabricError(response["hresult"], result.stderr.strip())
        result.check_returncode()
        return response

    def name_exists(self, name):
        return self._invoke("exists", name)["exists"]

    def create_name(self, name):
        self._invoke("create", name)

    def delete_name(self, name):
        self._invoke("delete", name)


def query(*args, timeout=25):
    return subprocess.check_output([CLI, *args], text=True, timeout=timeout).rstrip("\n")


def rows(*args):
    return list(csv.DictReader(query(*args).splitlines(), delimiter="\t"))


def wait_for(description, read, timeout=90):
    """Poll read-only queries while the gateway and replicas recover."""
    deadline = time.monotonic() + timeout
    while True:
        try:
            result = read()
            if result:
                return result
        except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
            result = error
        if time.monotonic() >= deadline:
            raise TimeoutError(f"Waiting for {description}; last result: {result!r}")
        time.sleep(1)


def ready_replicas(service, *options):
    partitions = rows("partition", "list", service, *options)
    if len(partitions) != 1 or partitions[0]["STATUS"] != "Ready":
        return []
    return [r for r in rows("replica", "list", partitions[0]["PARTITION_ID"], *options) if r["STATUS"] == "Ready"]


def package_pid(node, application, program):
    packages = rows("code-package", "list", node, application)
    if not packages:
        return None
    package, = packages
    if package["STATUS"] != "Active" or not package["PID"]:
        return None
    pid = int(package["PID"])
    process = Path("/proc") / str(pid)
    try:
        executable = (process / "exe").readlink()
        uid = process.stat().st_uid
    except (FileNotFoundError, ProcessLookupError):
        return None
    if uid != os.geteuid() or executable.name != program or not executable.is_relative_to(ROOT):
        raise AssertionError(f"Unexpected process for {application} on {node}: {pid} {executable}")
    return pid
