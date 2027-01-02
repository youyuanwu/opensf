#!/usr/bin/env python3
"""Manage a local Linux Service Fabric cluster in out/onebox."""

import argparse
import configparser
import fcntl
import os
from pathlib import Path
import re
import select
import shutil
import signal
import socket
import subprocess
import sys
import time


HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
ROOT = REPO / "out/onebox"
BIN = Path(os.environ.get("OPENSF_BUILD_DIR", REPO / "out/build/linux-dev")).absolute() / "bin"
HOST_CONFIG = ROOT / "FabricHost.cfg"
HOST_PID = ROOT / "FabricHost.pid"
LOG = ROOT / "console.log"
MARKER = ROOT / ".opensf-onebox"
IP = "127.0.0.1"


def port(index):
    return 19000 + index * 3


def settings():
    config = configparser.ConfigParser(interpolation=None)
    config.optionxform = str
    return config


def certificate_store(path):
    store = Path(path).resolve(strict=True)
    if not store.is_dir() or any(c in str(store) for c in "=;#\n\r"):
        raise ValueError("Expected a certificate directory without '=', ';', '#' or line breaks")
    return store


def check_pins(pins):
    if not all(re.fullmatch(r"[0-9a-fA-F]{40}", pin) for pin in pins) or len(set(map(str.lower, pins))) != 3:
        raise ValueError("Expected three distinct 40-digit hexadecimal thumbprints")


def setup(count, ssc_gateway=None, ssc_cluster=None):
    if ROOT.exists():
        raise RuntimeError(f"{ROOT} already exists. Use start to reuse it, or stop and clean first.")
    if any(c in str(ROOT) for c in "=;\n\r"):
        raise RuntimeError("FabricHost requires a checkout path without '=', ';' or line breaks")

    # Reuse the loopback quorum, lease and sparse log settings without test overrides.
    template = HERE / "templates/Fabric.cfg.in"
    node = settings()
    node.read_string(template.read_text().replace("@replicas@", str(count))
                     .replace("@quorum@", str(count // 2 + 1)))
    del node["Common"]
    del node["Hosting"]["EnableExitProcessCall"]
    node["Hosting"]["RunApplicationsAsCurrentUser"] = "true"
    node["Trace/File"]["Path"] = "Fabric"
    node["Votes"] = {str(i): f"SeedNode,{IP}:{port(i) + 1}" for i in range(count)}
    store = ROOT / "ImageStore"
    node["Management"] = {"ImageStoreConnectionString": f"file:{store}"}

    if ssc_gateway or ssc_cluster:
        # Keep non-root transport locks out of the shared /tmp/.service.fabric directory.
        node["Common"] = {"ObjectFolder": str(ROOT / "Objects")}
    if ssc_gateway:
        if count != 1:
            raise ValueError("--ssc-gateway requires a single node")
        store_path, gateway, user, admin = ssc_gateway
        gateway_store = certificate_store(store_path)
        check_pins((gateway, user, admin))
        node["FabricGateway"]["UseSscTls"] = "true"
        node["Security"] = {
            "ServerAuthCredentialType": "X509",
            "ClientRoleEnabled": "true",
            "ClientCertThumbprints": user,
            "AdminClientCertThumbprints": admin,
        }
    if ssc_cluster:
        if count != 3:
            raise ValueError("--ssc-cluster requires three nodes")
        stores = [certificate_store(path) for path in ssc_cluster[::2]]
        pins = ssc_cluster[1::2]
        check_pins(pins)
        node["Federation"]["UseSscTls"] = "true"
        node["Lease"]["UseSscTls"] = "true"
        node["Security"] = {
            "ClusterCredentialType": "X509",
            "ClusterProtectionLevel": "EncryptAndSign",
            "ClusterCertThumbprints": ",".join(pins),
            "ImplicitPeerTrustEnabled": "false",
        }

    host = settings()
    host["Hosting"] = node["Hosting"]
    host["FabricHost"] = {"ActivatorServiceAddress": f"{IP}:0", "StopTimeout": "45"}
    host["Trace/File"] = {"Level": "4", "Path": str(ROOT / "FabricHost")}
    host["Trace/Console"] = {"Level": "2"}
    ROOT.mkdir(mode=0o700)
    MARKER.write_text(f"{count}\n")
    store.mkdir()
    for i in range(count):
        directory = ROOT / f"Node{i}"
        directory.mkdir()
        node["FabricNode"] = {
            "NodeId": str(i),
            "InstanceName": f"nodeid:{i}",
            "WorkingDir": "Data",
            "IPAddressOrFQDN": IP,
            "ClientConnectionAddress": f"{IP}:{port(i)}",
            "NodeAddress": f"{IP}:{port(i) + 1}",
            "LeaseAgentAddress": f"{IP}:{port(i) + 2}",
            "RuntimeServiceAddress": f"{IP}:0",
            "GatewayIpcAddress": f"{IP}:0",
        }
        if ssc_gateway:
            node["FabricNode"]["ServerAuthX509StoreName"] = str(gateway_store)
            node["FabricNode"]["ServerAuthX509FindValue"] = gateway
        if ssc_cluster:
            node["FabricNode"]["ClusterX509StoreName"] = str(stores[i])
            node["FabricNode"]["ClusterX509FindValue"] = pins[i]
        config = directory / "Fabric.cfg"
        with config.open("w") as stream:
            node.write(stream)
        host[f"HostedService/Node{i}_Fabric"] = {
            "ExePath": str(BIN / "Fabric"),
            "WorkingDirectory": str(directory),
            "ServiceNodeName": f"nodeid:{i}",
            "Environment": f"FabricConfigFileName\\={config}",
            # Presence of this setting opts into graceful process shutdown on Linux.
            "CtrlCSenderPath": "SIGINT",
        }
    with HOST_CONFIG.open("w") as stream:
        host.write(stream)
    print(f"Configured {count} node(s) in {ROOT}")


def host_pid():
    if not HOST_PID.exists():
        return None
    pid = int(HOST_PID.read_text())
    if pid <= 1:
        raise RuntimeError(f"Invalid PID in {HOST_PID}")
    proc = Path(f"/proc/{pid}")
    try:
        # Never signal a reused PID or a host belonging to another cluster.
        if (proc / "exe").readlink().name.removesuffix(" (deleted)") != "FabricHost":
            return None
        if os.fsencode(f"FabricConfigFileName={HOST_CONFIG}") not in (proc / "environ").read_bytes().split(b"\0"):
            return None
    except (FileNotFoundError, ProcessLookupError):
        return None
    return pid


def nodes(pid):
    # FabricHost can replace a failed node, so discover its current children.
    children = {}
    for task in Path(f"/proc/{pid}/task").glob("*/children"):
        try:
            pids = task.read_text().split()
        except (FileNotFoundError, ProcessLookupError):
            continue
        for child in pids:
            proc = Path("/proc") / child
            try:
                if (proc / "exe").readlink().name.removesuffix(" (deleted)") == "Fabric":
                    children[(proc / "cwd").readlink()] = child
            except (FileNotFoundError, ProcessLookupError):
                continue
    return children


def status(count, starting=False):
    pid = host_pid()
    lines = [f"FabricHost: PID {pid}" if pid else "FabricHost: stopped"]
    children = nodes(pid) if pid else {}
    ready = True
    for i in range(count):
        child = children.get(ROOT / f"Node{i}")
        with socket.socket() as sock:
            sock.settimeout(0.5)
            listening = child and sock.connect_ex((IP, port(i))) == 0
        state = f"PID {child}" if child else "stopped"
        lines.append(f"Node{i}: {state}, {IP}:{port(i)} {'listening' if listening else 'unavailable'}")
        if not listening:
            ready = False
    if ready or not starting:
        print("\n".join(lines))
    return ready


def lock_stopped(marker):
    # FabricHost inherits this lock, even if the launcher or PID file is lost.
    try:
        fcntl.flock(marker, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError as e:
        raise RuntimeError("The onebox is in use. Stop it first.") from e


def stop(marker):
    pid = host_pid()
    if pid:
        fd = os.pidfd_open(pid)
        try:
            if host_pid() != pid:
                raise RuntimeError("FabricHost changed during shutdown; check status")
            signal.pidfd_send_signal(fd, signal.SIGTERM)
            poll = select.poll()
            poll.register(fd, select.POLLIN)
            if not poll.poll(60000):
                raise RuntimeError(f"FabricHost did not exit; check {LOG}")
        finally:
            os.close(fd)
    lock_stopped(marker)
    HOST_PID.unlink(missing_ok=True)
    print("FabricHost stopped")


def start(count, marker):
    for name in ("FabricHost", "Fabric"):
        if not os.access(BIN / name, os.X_OK):
            raise RuntimeError("Build first: cmake --build --preset linux-dev --target FabricHost Fabric")
    for p in range(port(0), port(count)):
        with socket.socket() as sock:
            sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            try:
                sock.bind((IP, p))
            except OSError as e:
                raise RuntimeError(f"Cannot bind {IP}:{p}: {e}") from e

    env = {"FabricConfigFileName": str(HOST_CONFIG), "FabricDataRoot": str(ROOT),
           "FabricLogRoot": str(ROOT), "PATH": os.defpath}
    with LOG.open("ab") as console:
        offset = console.tell()
        host = subprocess.Popen([BIN / "FabricHost", "--console", "--skipfabricsetup"],
                                cwd=ROOT, env=env, start_new_session=True,
                                pass_fds=(marker.fileno(),),
                                stdin=subprocess.DEVNULL, stdout=console, stderr=subprocess.STDOUT)
    try:
        HOST_PID.write_text(f"{host.pid}\n")
        deadline = time.monotonic() + 90
        with LOG.open("rb") as log:
            log.seek(offset)
            output = b""
            while time.monotonic() < deadline:
                if host.poll() is not None:
                    raise RuntimeError(f"FabricHost exited with {host.returncode}; check {LOG}")
                output += log.read()
                if b"Failover Manager is ready." in output and status(count, starting=True):
                    print("Failover Manager is ready.")
                    return
                time.sleep(0.5)
        raise RuntimeError(f"Timed out waiting for Failover Manager and node gateways; check {LOG}")
    except (OSError, RuntimeError, KeyboardInterrupt):
        if host.poll() is None:
            host.terminate()
            host.wait(timeout=60)
        HOST_PID.unlink(missing_ok=True)
        raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    configure = commands.add_parser("setup", help="generate cluster configuration")
    configure.add_argument("--nodes", type=int, choices=(1, 3), default=1)
    configure.add_argument("--ssc-gateway", nargs=4, metavar=("STORE", "GATEWAY", "USER", "ADMIN"),
                           help="single-node SSC gateway: server PEM directory and three SHA-1 thumbprints")
    configure.add_argument("--ssc-cluster", nargs=6, metavar=("STORE0", "PIN0", "STORE1", "PIN1", "STORE2", "PIN2"),
                           help="three-node SSC Federation and Lease: PEM directory and SHA-1 thumbprint per node")
    commands.add_parser("start", help="launch FabricHost and wait for the node gateways and Failover Manager")
    commands.add_parser("status", help="show the host, node PIDs and gateway availability")
    commands.add_parser("stop", help="shut down the host and nodes, retaining data")
    commands.add_parser("restart", help="stop and start with the existing data")
    commands.add_parser("clean", help="delete a stopped onebox, including its data and image store")
    args = parser.parse_args()
    if os.geteuid() == 0:
        parser.error("Run the local onebox as a normal user, not root")
    ROOT.parent.mkdir(exist_ok=True)
    with (ROOT.parent / ".onebox.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if ROOT.is_symlink() or MARKER.is_symlink():
            raise RuntimeError("Refusing to use a symlinked onebox")
        if args.command == "setup":
            setup(args.nodes, args.ssc_gateway, args.ssc_cluster)
            return
        if not MARKER.is_file():
            raise RuntimeError("No configured onebox. Run: python3 opensf/onebox/onebox.py setup")
        with MARKER.open() as marker:
            count = int(marker.read())
            if count not in (1, 3):
                raise RuntimeError(f"Invalid onebox marker: {MARKER}")
            if args.command == "status":
                return 0 if status(count) else 1
            if args.command in ("stop", "restart"):
                stop(marker)
                if args.command == "stop":
                    return
            else:
                lock_stopped(marker)
            if host_pid():
                raise RuntimeError("FabricHost is already running")
            if args.command == "clean":
                shutil.rmtree(ROOT)
                print(f"Removed {ROOT}")
            else:
                start(count, marker)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, RuntimeError, ValueError, subprocess.TimeoutExpired) as error:
        sys.exit(f"onebox: {error}")
