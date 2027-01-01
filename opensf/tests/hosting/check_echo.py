"""Read-only smoke test for the EchoService sample on a running onebox."""

import socket
import unittest

from onebox_client import package_pid, query, ready_replicas, wait_for

SERVICE = "fabric:/Echo/EchoService"


def ready_replica():
    replicas = ready_replicas(SERVICE)
    if replicas:
        address = query("service", "resolve", SERVICE)
        for replica in replicas:
            if replica["ADDRESS"] == address and package_pid(replica["NODE"], "fabric:/Echo", "EchoService"):
                return replica


class EchoTest(unittest.TestCase):
    def test_deployed_echo(self):
        replica = wait_for("a ready Echo replica matching the resolved endpoint", ready_replica)
        host, port = replica["ADDRESS"].split(":")
        self.assertEqual(host, "127.0.0.1")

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
