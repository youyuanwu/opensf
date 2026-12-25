"""Verify the deployed three-replica counter. Never retry a write."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import socket
import time

from onebox_client import package_pid, query, rows


SERVICE = "fabric:/Counter/CounterService"


def ready_primary():
    deadline = time.monotonic() + 90
    while True:
        partitions = rows("partition", "list", SERVICE)
        if len(partitions) == 1 and partitions[0]["STATUS"] == "Ready":
            partition = partitions[0]["PARTITION_ID"]
            replicas = rows("replica", "list", partition)
            ready = [r for r in replicas if r["STATUS"] == "Ready"]
            roles = sorted(r["ROLE"] for r in ready)
            if roles == ["ActiveSecondary", "ActiveSecondary", "Primary"] and len({r["NODE"] for r in ready}) == 3:
                primary = next(r for r in ready if r["ROLE"] == "Primary")
                if primary["ADDRESS"] and primary["ADDRESS"] == query("service", "resolve", SERVICE):
                    pid = package_pid(primary["NODE"], "fabric:/Counter", "CounterService")
                    print(f"{partition}: primary {primary['NODE']} PID {pid}, {primary['ADDRESS']}")
                    return primary["ADDRESS"]
        if time.monotonic() >= deadline:
            raise TimeoutError(f"Counter did not reach three ready replicas: {partitions}")
        time.sleep(1)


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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--expect", type=int, help="require this value before any write")
    writes = parser.add_mutually_exclusive_group()
    writes.add_argument("--increment", action="store_true", help="commit one increment and read it back")
    writes.add_argument("--concurrent-increments", action="store_true", help="commit eight simultaneous increments")
    args = parser.parse_args()
    address = ready_primary()
    before = request(address, "GET")
    if args.expect is not None and args.expect != before:
        raise AssertionError(f"Expected {args.expect}, found {before}")
    if args.increment:
        committed = request(address, "INCR")
        if committed != before + 1 or request(address, "GET") != committed:
            raise AssertionError("Increment did not advance the counter exactly once")
    if args.concurrent_increments:
        count = 8
        with ThreadPoolExecutor(max_workers=count) as pool:
            replies = list(pool.map(lambda _: request(address, "INCR"), range(count)))
        if sorted(replies) != list(range(before + 1, before + count + 1)) or request(address, "GET") != before + count:
            raise AssertionError(f"Concurrent increments did not serialize: {replies}")


if __name__ == "__main__":
    main()
