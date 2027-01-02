"""Verify Naming failover with SSC Federation and Lease under FabricHost."""

from contextlib import contextmanager
import os
from pathlib import Path
import signal
import sys
import time
import unittest

from onebox_client import NamingClient, ready_replicas, rows, wait_for
from onebox_fixture import BUILD, DisposableOnebox, REPO, ROOT

sys.path.insert(0, str(REPO))
from opensf.onebox import onebox
sys.path.pop(0)


NODES = {f"nodeid:{i}": i for i in range(3)}


def gateway(index):
    return f"{onebox.IP}:{onebox.port(index)}"


def naming_primary(address, expected):
    options = ("--gateway", address)
    up = {n["NAME"] for n in rows("node", "list", *options) if n["STATUS"] == "Up"}
    if up != expected:
        return None
    replicas = ready_replicas("fabric:/System/NamingService", *options)
    if {r["NODE"] for r in replicas} != expected:
        return None
    if sorted(r["ROLE"] for r in replicas) != ["ActiveSecondary"] * (len(expected) - 1) + ["Primary"]:
        return None
    return next(r["NODE"] for r in replicas if r["ROLE"] == "Primary")


class SscClusterTest(DisposableOnebox, unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        roles = [f"Node{i}" for i in range(3)]
        directory, pins = cls.create_identities(*roles)
        identities = [arg for role in roles for arg in (directory / role, pins[role])]
        cls.setup_onebox("--nodes", "3", "--ssc-cluster", *identities)

    @contextmanager
    def pause_primary(self, index):
        self.check_marker("pause a node in")
        host = onebox.host_pid()
        self.assertIsNotNone(host)
        directory = ROOT / f"Node{index}"
        pid = onebox.nodes(host)[directory]
        fd = os.pidfd_open(int(pid))
        try:
            self.check_marker("pause a node in")
            self.assertEqual(onebox.host_pid(), host)
            self.assertEqual(onebox.nodes(host)[directory], pid)
            self.assertTrue((Path("/proc") / pid / "exe").samefile(BUILD / "bin/Fabric"))
            # Hold the failed primary down until the surviving quorum commits a write.
            signal.pidfd_send_signal(fd, signal.SIGSTOP)
            try:
                yield
            finally:
                signal.pidfd_send_signal(fd, signal.SIGKILL)
        finally:
            os.close(fd)
        wait_for("FabricHost to replace the failed node",
                 lambda: onebox.nodes(host).get(directory) not in (None, pid))

    def test_naming_failover(self):
        wait_for("three ready Naming replicas", lambda: naming_primary(gateway(0), set(NODES)))
        # Fresh seed voters need a full lease and arbitration history before a crash.
        config = onebox.settings()
        config.read(ROOT / "Node0/Fabric.cfg")
        time.sleep(sum(config.getfloat("Federation", key) for key in ("MaxLeaseDuration", "MaxArbitrationTimeout")))
        primary = wait_for("stable Naming primary", lambda: naming_primary(gateway(0), set(NODES)))
        index = NODES[primary]
        survivor = gateway((index + 1) % 3)
        client = NamingClient(gateway=survivor)
        before, after = "fabric:/BeforeSscFailover", "fabric:/AfterSscFailover"
        client.create_name(before)
        self.assertTrue(client.name_exists(before))

        print(f"Pausing Naming primary {primary}; querying through {survivor}", flush=True)
        with self.pause_primary(index):
            replacement = wait_for("Naming primary on the surviving quorum",
                                   lambda: naming_primary(survivor, set(NODES) - {primary}))
            self.assertNotEqual(primary, replacement)
            print(f"Naming primary moved to {replacement}", flush=True)
            self.assertTrue(client.name_exists(before))
            client.create_name(after)
            self.assertTrue(client.name_exists(after))

        wait_for("three ready replicas after rejoin", lambda: naming_primary(survivor, set(NODES)))
        restored = NamingClient(gateway=gateway(index))
        self.assertTrue(restored.name_exists(before))
        self.assertTrue(restored.name_exists(after))
        self.run_launcher("restart")
        wait_for("three ready replicas after restart", lambda: naming_primary(gateway(index), set(NODES)))
        self.assertTrue(restored.name_exists(before))
        self.assertTrue(restored.name_exists(after))


if __name__ == "__main__":
    unittest.main()
