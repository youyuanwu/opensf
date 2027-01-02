"""Run the live samples on a disposable three-node Linux onebox."""

import os
import subprocess
import unittest

import check_counter
import check_echo
from onebox_client import CLI, query, rows, wait_for
from onebox_fixture import BUILD, DisposableOnebox


def three_nodes_up():
    nodes = rows("node", "list")
    return {n["NAME"] for n in nodes if n["STATUS"] == "Up"} == {"nodeid:0", "nodeid:1", "nodeid:2"}


class OneboxTest(DisposableOnebox, check_echo.EchoTest, check_counter.CounterTest):
    @classmethod
    def setUpClass(cls):
        for binary in (CLI, BUILD / "test/OpenSF.FabricClient.Test",
                       BUILD / "samples/EchoPackage/Echo/Code/EchoService",
                       BUILD / "samples/CounterPackage/Counter/Code/CounterService"):
            if not os.access(binary, os.X_OK):
                raise FileNotFoundError(f"Build the onebox test prerequisites first: {binary}")

        cls.setup_onebox("--nodes", "3")
        wait_for("all three onebox nodes", three_nodes_up)
        wait_for("Cluster Manager", lambda: query("app", "types"))
        for name in ("Echo", "Counter"):
            package = BUILD / "samples" / f"{name}Package"
            store = f"{name}-v1"
            query("app", "upload", package, store)
            query("app", "provision", store, timeout=90)
            query("app", "create", f"fabric:/{name}", f"{name}App", "1.0", timeout=90)

    def test_native_client(self):
        subprocess.run([BUILD / "test/OpenSF.FabricClient.Test", "--onebox"], check=True, timeout=60)

    def test_counter_survives_restart(self):
        address, before = self.read_counter()
        committed = check_counter.request(address, "INCR")
        self.assertEqual(committed, before + 1)
        self.run_launcher("restart")
        wait_for("all three nodes after restart", three_nodes_up)
        _, recovered = self.read_counter()
        self.assertEqual(recovered, committed)


if __name__ == "__main__":
    unittest.main()
