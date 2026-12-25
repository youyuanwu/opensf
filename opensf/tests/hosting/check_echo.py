"""Read-only smoke test for the EchoService sample on a running onebox."""

import csv
import os
from pathlib import Path
import socket
import subprocess
import time
import unittest


REPO = Path(__file__).resolve().parents[3]
CLI = REPO / "out/build/linux-dev/bin/sfctl"
SERVICE = "fabric:/Echo/EchoService"


def query(*args):
    return subprocess.check_output([CLI, *args], text=True, timeout=25).strip()


def rows(*args):
    return list(csv.DictReader(query(*args).splitlines(), delimiter="\t"))


class EchoTest(unittest.TestCase):
    def ready_replica(self):
        # A replacement code package can be Active before FM publishes its new replica.
        deadline = time.monotonic() + 20
        while True:
            partitions = rows("partition", "list", SERVICE)
            if len(partitions) == 1 and partitions[0]["STATUS"] == "Ready":
                replicas = rows("replica", "list", partitions[0]["PARTITION_ID"])
                address = query("service", "resolve", SERVICE)
                for replica in replicas:
                    if replica["STATUS"] == "Ready" and replica["ADDRESS"] == address:
                        return replica
            if time.monotonic() >= deadline:
                self.fail(f"No ready replica matching the resolved endpoint: {partitions}")
            time.sleep(0.25)

    def test_deployed_echo(self):
        replica = self.ready_replica()
        host, port = replica["ADDRESS"].split(":")
        self.assertEqual(host, "127.0.0.1")
        package, = rows("code-package", "list", replica["NODE"], "fabric:/Echo")
        self.assertEqual(package["STATUS"], "Active")
        process = Path("/proc") / str(int(package["PID"]))
        self.assertEqual(process.stat().st_uid, os.geteuid())
        executable = (process / "exe").readlink()
        self.assertEqual(executable.name, "EchoService")
        self.assertTrue(executable.is_relative_to(REPO / "out/onebox"))

        with socket.create_connection((host, int(port)), timeout=5) as client:
            for payload in (b"hello\n", bytes(range(256)) * 512, b"\0end\0"):
                client.sendall(payload)
                received = bytearray()
                while len(received) < len(payload):
                    chunk = client.recv(4096)
                    self.assertTrue(chunk, "Connection closed before the complete reply")
                    received.extend(chunk)
                self.assertEqual(received, payload)
            client.shutdown(socket.SHUT_WR)
            self.assertEqual(client.recv(1), b"")


if __name__ == "__main__":
    unittest.main()
