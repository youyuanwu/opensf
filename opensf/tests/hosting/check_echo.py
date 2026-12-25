"""Read-only smoke test for the EchoService sample on a running onebox."""

import socket
import time
import unittest

from onebox_client import package_pid, query, rows

SERVICE = "fabric:/Echo/EchoService"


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
        package_pid(replica["NODE"], "fabric:/Echo", "EchoService")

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
