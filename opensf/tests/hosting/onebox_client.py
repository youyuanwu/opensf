"""CLI and process checks shared by the live onebox sample tests."""

import csv
import os
from pathlib import Path
import subprocess
import time


REPO = Path(__file__).resolve().parents[3]
BUILD = Path(os.environ.get("OPENSF_BUILD_DIR", REPO / "out/build/linux-dev")).absolute()
ROOT = REPO / "out/onebox"
CLI = BUILD / "bin/sfctl"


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


def ready_replicas(service):
    partitions = rows("partition", "list", service)
    if len(partitions) != 1 or partitions[0]["STATUS"] != "Ready":
        return []
    return [r for r in rows("replica", "list", partitions[0]["PARTITION_ID"]) if r["STATUS"] == "Ready"]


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
