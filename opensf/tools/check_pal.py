"""Reject SF PAL runtime dependencies outside its compatibility tests."""

import argparse
from pathlib import Path
import subprocess
import sys


REQUIRED_ARCHIVES = {
    "Serialization", "ktlcore", "ktlfull", "Federation", "ServiceModel", "Transport",
    "Common", "opensf_os_module", "Hosting2", "LogRecordLib", "LogicalLog", "ReliableCollectionRuntimeImpl",
    "ClusterManager", "StoreService", "EntreeService", "FabricNode", "Failover", "Testability",
    "KtlLoggerShimUDriver", "KtlLoggerShimUnify", "ReliableConcurrentQueue",
    "KComAdapter", "LoggingReplicator", "TStore", "statemanager", "txnreplicator.testcommon",
    "ApiWrappers", "Replication", "ServiceGroup", "data.utilities", "DnsService", "DnsServiceConfig",
    "CentralSecretService", "ImageStore", "NetworkInventoryManager", "TestHooks", "Lease", "LeaseAgent",
    "FabricCommonStatic", "FabricRuntime",
    "Store", "TransactionalReplicator", "data.testcommon", "txnreplicator.common",
}
REQUIRED_LINKS = {
    "src/prod/SerializationRoundTrip", "test/KTimerAwaitableTest",
    "test/OpenSF.CommonPrimitives.Test", "test/OpenSF.Os.Test", "test/OpenSF.StructuredTrace.Test",
    "lib/libFabricCommon.so", "lib/libFabricRuntime.so",
    "bin/Fabric", "bin/FabricHost", "bin/FabricGateway", "bin/FabricTypeHost",
    "bin/FabricCSS", "bin/FabricRM", "bin/FileStoreService", "bin/FabricDnsService",
}
PAL_COMPAT_TEST = "test/OpenSF.Synchronization.Test"


def symbols(option, kinds, *files):
    output = subprocess.check_output(["nm", "-gP", option, *files], text=True)
    for line in output.splitlines():
        fields = line.split()
        if len(fields) >= 2 and fields[1] in kinds:
            yield fields[0]


def audit(build, snapshot):
    lib = build / "lib"
    # Exclude weak definitions: these include STL instantiations and inline
    # functions from shared headers. Compare mangled names, not display names.
    exports = set(symbols("--defined-only", "TDBRSC", lib / "libPal.a"))
    if not exports:
        raise ValueError("no PAL symbols found; build the native targets first")

    # Use the active build graph, not leftover archives from previous configurations.
    targets = subprocess.check_output(["ninja", "-t", "targets", "all"], cwd=build, text=True)
    archives = {}
    links = set()
    for line in targets.splitlines():
        target, _, rule = line.partition(": ")
        if target.startswith("lib/lib") and target.endswith(".a") and target != "lib/libPal.a":
            archives[Path(target).stem[3:]] = build / target
        if any(kind in rule for kind in ("_EXECUTABLE_LINKER", "_SHARED_LIBRARY_LINKER", "_MODULE_LIBRARY_LINKER")):
            links.add(target)
    errors = []
    for name in sorted(REQUIRED_ARCHIVES - archives.keys()):
        errors.append(f"{name}: missing archive; build the native targets first")

    count = 0
    for name, archive in sorted(archives.items()):
        # Inspect individual members even if another member supplies a weak
        # fallback (notably ktlpal.cpp). A successful final link can hide these.
        refs = exports.intersection(symbols("--undefined-only", "U", archive))
        count += len(refs)
        if snapshot:
            if refs:
                print(name, *sorted(refs))
            continue
        if refs:
            errors.append(f"{name}: unexpected PAL references: {', '.join(sorted(refs))}")

    for target in sorted((REQUIRED_LINKS | {PAL_COMPAT_TEST}) - links):
        errors.append(f"{target}: missing link target")

    # Inspect actual link inputs, not the order-only dependencies of packaging steps.
    pal_links = set()
    for target in sorted(links):
        query = subprocess.check_output(["ninja", "-t", "query", target], cwd=build, text=True)
        inputs = query.split("  outputs:", 1)[0].splitlines()[2:]
        paths = [line.strip().removeprefix("| ") for line in inputs if not line.startswith("    ||")]
        if "lib/libPal.a" in paths:
            pal_links.add(target)
            if target != PAL_COMPAT_TEST:
                errors.append(f"{target}: unexpected libPal.a link")

        # Direct test and product objects can also bind to weak KTL fallbacks.
        objects = [build / path for path in paths if path.endswith(".o")]
        if not objects:
            continue
        refs = exports.intersection(symbols("--undefined-only", "U", *objects))
        if target == PAL_COMPAT_TEST:
            refs.difference_update({"InitOnceExecuteOnce", "_wtoi"})
        if refs:
            if snapshot:
                print(target, *sorted(refs))
            else:
                errors.append(f"{target}: unexpected PAL references: {', '.join(sorted(refs))}")

    if not snapshot:
        print(f"Checked {len(archives)} archives: {count} archive/symbol pairs. "
              f"Checked {len(links)} link targets: {len(pal_links)} linked to PAL.")

    if errors:
        print(*errors, sep="\n", file=sys.stderr)
        return 1
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=Path("out/build/linux-dev"))
    parser.add_argument("--snapshot", action="store_true",
                        help="print unexpected direct archive and object references instead of checking them")
    args = parser.parse_args()
    try:
        return audit(args.build_dir, args.snapshot)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
