"""Reject SF PAL runtime dependencies in all native libraries, programs and tests."""

import argparse
from pathlib import Path
import subprocess
import sys


PAL_SYMBOLS = Path(__file__).with_name("pal_symbols.txt")
REQUIRED_ARCHIVES = {
    "Serialization", "ktlcore", "ktlfull", "Federation", "ServiceModel", "Transport",
    "Common", "opensf_os_system_module", "opensf_os_module", "Hosting2", "SfComponentModules",
    "LogRecordLib", "LogicalLog", "ReliableCollectionRuntimeImpl",
    "ClusterManager", "StoreService", "EntreeService", "FabricNode", "Failover", "Testability",
    "KtlLoggerShimUnify", "ReliableConcurrentQueue",
    "KComAdapter", "LoggingReplicator", "TStore", "statemanager", "txnreplicator.testcommon",
    "ApiWrappers", "Replication", "ServiceGroup", "data.utilities", "DnsService", "DnsServiceConfig",
    "CentralSecretService", "ImageStore", "NetworkInventoryManager", "TestHooks", "Lease", "LeaseAgent",
    "FabricCommonStatic", "FabricRuntime",
    "Store", "TransactionalReplicator", "data.testcommon", "txnreplicator.common",
}
CORE_ONLY_LINKS = {"src/prod/SerializationRoundTrip", "test/OpenSF.KtlCore.Test"}
REQUIRED_LINKS = {
    *CORE_ONLY_LINKS, "test/KTimerAwaitableTest",
    "test/OpenSF.CommonPrimitives.Test", "test/OpenSF.Os.Test", "test/OpenSF.StructuredTrace.Test",
    "test/OpenSF.Synchronization.Test",
    "lib/libFabricCommon.so", "lib/libFabricRuntime.so",
    "bin/Fabric", "bin/FabricHost", "bin/FabricGateway", "bin/FabricTypeHost",
    "bin/FabricCSS", "bin/FabricRM", "bin/FileStoreService", "bin/FabricDnsService",
}


def undefined_symbols(*files):
    output = subprocess.check_output(["nm", "-gP", "--undefined-only", *files], text=True)
    for line in output.splitlines():
        fields = line.split()
        if len(fields) >= 2 and fields[1] == "U":
            yield fields[0]


def audit(build, snapshot):
    # Strong global definitions from the retired Linux archive, before demangling.
    exports = set(PAL_SYMBOLS.read_text().splitlines())
    if not exports:
        raise ValueError(f"empty PAL symbol list: {PAL_SYMBOLS}")

    # Use the active build graph, not leftover archives from previous configurations.
    targets = subprocess.check_output(["ninja", "-t", "targets", "all"], cwd=build, text=True)
    archives = {}
    links = set()
    for line in targets.splitlines():
        target, _, rule = line.partition(": ")
        if Path(target).name == "libPal.a":
            raise ValueError(f"unexpected PAL build target: {target}")
        if target.startswith("lib/lib") and target.endswith(".a"):
            archives[Path(target).stem[3:]] = build / target
        if any(kind in rule for kind in ("_EXECUTABLE_LINKER", "_SHARED_LIBRARY_LINKER", "_MODULE_LIBRARY_LINKER")):
            links.add(target)
    errors = []
    for name in sorted(REQUIRED_ARCHIVES - archives.keys()):
        errors.append(f"{name}: missing archive; build the native targets first")

    count = 0
    for name, archive in sorted(archives.items()):
        # Inspect individual members even if another member supplies a weak
        # fallback. A successful final link can hide these.
        refs = exports.intersection(undefined_symbols(archive))
        count += len(refs)
        if snapshot:
            if refs:
                print(name, *sorted(refs))
            continue
        if refs:
            errors.append(f"{name}: unexpected PAL references: {', '.join(sorted(refs))}")

    for target in sorted(REQUIRED_LINKS - links):
        errors.append(f"{target}: missing link target")

    # Inspect actual link inputs, not the order-only dependencies of packaging steps.
    pal_links = set()
    for target in sorted(links):
        query = subprocess.check_output(["ninja", "-t", "query", target], cwd=build, text=True)
        inputs = query.split("  outputs:", 1)[0].splitlines()[2:]
        paths = [line.strip().removeprefix("| ") for line in inputs if not line.startswith("    ||")]
        if any(Path(path).name == "libPal.a" for path in paths):
            pal_links.add(target)
            errors.append(f"{target}: unexpected libPal.a link")

        if target in CORE_ONLY_LINKS:
            libraries = {Path(path).name for path in paths}
            if "libktlcore.a" not in libraries:
                errors.append(f"{target}: missing ktlcore")
            for library in sorted(libraries & {"libktlfull.a", "libktltrace.a", "libopensf_os_module.a",
                                               "libOpenSFWorkerPool.a", "libOpenSFTimerService.a"}):
                errors.append(f"{target}: unexpected full runtime dependency: {library}")

        # Direct test and product objects can also bind to weak KTL fallbacks.
        objects = [build / path for path in paths if path.endswith(".o")]
        if not objects:
            continue
        refs = exports.intersection(undefined_symbols(*objects))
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
