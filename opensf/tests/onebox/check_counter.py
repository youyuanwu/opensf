"""Verify the three-replica counter on a running onebox. Never retry a write."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import socket
import unittest

from onebox_client import package_pid, query, ready_replicas, wait_for


SERVICE = "fabric:/Counter/CounterService"


def ready_primary():
    ready = ready_replicas(SERVICE)
    roles = sorted(r["ROLE"] for r in ready)
    if roles == ["ActiveSecondary", "ActiveSecondary", "Primary"] and len({r["NODE"] for r in ready}) == 3:
        primary = next(r for r in ready if r["ROLE"] == "Primary")
        if primary["ADDRESS"] and primary["ADDRESS"] == query("service", "resolve", SERVICE):
            pid = package_pid(primary["NODE"], "fabric:/Counter", "CounterService")
            if pid:
                print(f"Counter primary {primary['NODE']} PID {pid}, {primary['ADDRESS']}")
                return primary["ADDRESS"]


def request(address, command):
    host, port = address.split(":")
    if host != "127.0.0.1":
        raise ValueError(f"Not a loopback address: {address}")
    with socket.create_connection((host, int(port)), timeout=10) as client:
        client.sendall(command.encode("ascii") + b"\n")
        with client.makefile("rb") as stream:
            reply = stream.readline(64)
    if not reply.endswith(b"\n") or not reply[:-1].isdigit():
        raise RuntimeError(f"{command} failed: {reply!r}")
    print(f"{command}: {int(reply)}")
    return int(reply)


class CounterTest(unittest.TestCase):
    expected = None

    def read_counter(self):
        address = wait_for("three ready Counter replicas and a resolved primary", ready_primary)
        value = request(address, "GET")
        if self.expected is not None:
            self.assertEqual(value, self.expected)
        return address, value

    def test_counter_increment(self):
        address, before = self.read_counter()
        self.assertEqual(request(address, "INCR"), before + 1)
        self.assertEqual(request(address, "GET"), before + 1)

    def test_counter_concurrent_increments(self):
        address, before = self.read_counter()
        count = 8
        with ThreadPoolExecutor(max_workers=count) as pool:
            replies = list(pool.map(lambda _: request(address, "INCR"), range(count)))
        self.assertEqual(sorted(replies), list(range(before + 1, before + count + 1)))
        self.assertEqual(request(address, "GET"), before + count)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--expect", type=int, help="require this value before any write")
    writes = parser.add_mutually_exclusive_group()
    writes.add_argument("--increment", action="store_true", help="commit one increment and read it back")
    writes.add_argument("--concurrent-increments", action="store_true", help="commit eight simultaneous increments")
    args = parser.parse_args()
    case = CounterTest()
    case.expected = args.expect
    if args.increment:
        case.test_counter_increment()
    elif args.concurrent_increments:
        case.test_counter_concurrent_increments()
    else:
        case.read_counter()
