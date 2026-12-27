"""Check native static archives for new references to the SF PAL runtime."""

import argparse
from pathlib import Path
import subprocess
import sys


BASELINE = Path(__file__).with_name("pal_dependencies.txt")
PAL_FREE = {
    "Serialization", "ktlcore", "ktlfull", "Federation", "ServiceModel", "Transport",
    "Common", "opensf_os_module", "Hosting2", "LogRecordLib", "LogicalLog", "ReliableCollectionRuntimeImpl",
    "ClusterManager", "StoreService", "EntreeService", "FabricNode", "Failover", "Testability",
    "KtlLoggerShimUDriver", "KtlLoggerShimUnify", "ReliableConcurrentQueue",
    "KComAdapter", "LoggingReplicator", "TStore", "statemanager", "txnreplicator.testcommon",
    "ApiWrappers", "Replication", "ServiceGroup", "data.utilities", "DnsService", "DnsServiceConfig",
    "CentralSecretService", "ImageStore", "NetworkInventoryManager", "TestHooks", "Lease", "LeaseAgent",
    "Store", "TransactionalReplicator", "data.testcommon", "txnreplicator.common",
}
STANDALONE = ("src/prod/SerializationRoundTrip", "test/KTimerAwaitableTest",
              "test/OpenSF.CommonPrimitives.Test", "test/OpenSF.Os.Test")


def symbols(archive, option, kinds):
    output = subprocess.check_output(["nm", "-gP", option, archive], text=True)
    for line in output.splitlines():
        fields = line.split()
        if len(fields) >= 2 and fields[1] in kinds:
            yield fields[0]


def audit(build, snapshot):
    lib = build / "lib"
    # Exclude weak definitions: these include STL instantiations and inline
    # functions from shared headers. Compare mangled names, not display names.
    exports = set(symbols(lib / "libPal.a", "--defined-only", "TDBRSC"))
    if not exports:
        raise ValueError("no PAL symbols found; build the native targets first")

    # Use the active build graph, not leftover archives from previous configurations.
    targets = subprocess.check_output(["ninja", "-t", "targets", "all"], cwd=build, text=True)
    archives = {}
    for line in targets.splitlines():
        target = line.partition(": ")[0]
        if target.startswith("lib/lib") and target.endswith(".a") and target != "lib/libPal.a":
            archives[Path(target).stem[3:]] = build / target
    allowed = {}
    if not snapshot:
        for line in BASELINE.read_text().splitlines():
            name, *refs = line.split()
            allowed[name] = set(refs)

    errors = []
    for name in sorted((PAL_FREE | allowed.keys()) - archives.keys()):
        errors.append(f"{name}: missing archive; build the native targets first")

    count = 0
    for name, archive in sorted(archives.items()):
        # Inspect individual members even if another member supplies a weak
        # fallback (notably ktlpal.cpp). A successful final link can hide these.
        refs = exports.intersection(symbols(archive, "--undefined-only", "U"))
        count += len(refs)
        if snapshot:
            if refs:
                print(name, *sorted(refs))
            continue
        new = refs if name in PAL_FREE else refs - allowed.get(name, set())
        if new:
            errors.append(f"{name}: unexpected PAL references: {', '.join(sorted(new))}")
        if refs or name in PAL_FREE:
            print(f"{name}: {len(refs)}")

    if not snapshot:
        # Catch a redundant transitive link dependency even if no PAL member
        # would be extracted by the linker.
        for target in STANDALONE:
            link = subprocess.check_output(["ninja", "-t", "query", target], cwd=build, text=True)
            if "libPal.a" in link:
                errors.append(f"{target}: still links libPal.a")
        print(f"Checked {len(archives)} archives: {count} archive/symbol pairs.")

    if errors:
        print(*errors, sep="\n", file=sys.stderr)
        return 1
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=Path("out/build/linux-dev"))
    parser.add_argument("--snapshot", action="store_true",
                        help="print the current archive/symbol inventory for review instead of checking it")
    args = parser.parse_args()
    try:
        return audit(args.build_dir, args.snapshot)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
