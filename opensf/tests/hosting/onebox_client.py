"""CLI and process checks shared by the live onebox sample tests."""

import csv
import os
from pathlib import Path
import subprocess


REPO = Path(__file__).resolve().parents[3]
CLI = REPO / "out/build/linux-dev/bin/sfctl"


def query(*args):
    return subprocess.check_output([CLI, *args], text=True, timeout=25).strip()


def rows(*args):
    return list(csv.DictReader(query(*args).splitlines(), delimiter="\t"))


def package_pid(node, application, program):
    package, = rows("code-package", "list", node, application)
    if package["STATUS"] != "Active":
        raise AssertionError(f"Package not active on {node}: {package}")
    pid = int(package["PID"])
    process = Path("/proc") / str(pid)
    executable = (process / "exe").readlink()
    if (process.stat().st_uid != os.geteuid() or executable.name != program
            or not executable.is_relative_to(REPO / "out/onebox")):
        raise AssertionError(f"Unexpected process for {application} on {node}: {pid} {executable}")
    return pid
