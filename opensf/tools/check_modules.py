"""Check the native module boundaries after a complete linux-dev build."""

import argparse
import json
from pathlib import Path
import re
import subprocess
import sys


# Include standalone registration sources even when they need no module scan.
PCH_FREE = {
    "objects_Common", "objects_Common_Threadpool", "Common.Test",
    "objects_servicemodel", "ServiceModel.Test", "FabricCommonStatic",
    "objects_ImageModel", "ImageModel.Test", "objects_LeaseAgent",
    "objects_Federation", "Federation.Test", "FederationLoopback.Test",
    "objects_Transport", "Transport.Test", "objects_TcpServiceCommunication",
    "TcpServiceCommunication.Test", "Hosting2", "Hosting2.Test", "objects_ApiWrappers",
    "objects_DnsServiceConfig", "objects_ResourceMonitorConfig", "objects_FailoverCommon",
    "objects_Failover", "objects_FailoverFM", "FM.Test", "objects_FailoverRA", "RA.Test",
    "objects_LoadBalancingCommon", "objects_LoadBalancing", "LoadBalancing.Test",
    "objects_replication", "Replication.Test", "objects_store", "objects_store_repairpolicy",
    "objects_NamingCommon", "objects_StoreService", "objects_EntreeService", "Naming.Test",
    "objects_ClientServerTransport", "objects_Client", "Client.Test",
    "objects_Query", "objects_HealthManager", "objects_ClusterManager",
    "objects_kcomadapter", "objects_KtlLoggerNode", "objects_data_utilities",
    "objects_LogicalLog", "objects_txnreplicator_common", "objects_statemanager",
    "objects_LogRecordLib", "objects_LoggingReplicator", "objects_TransactionalReplicator",
    "objects_TStore", "objects_ReliableCollectionRuntimeImpl", "objects_data_testcommon",
    "objects_txnreplicator_testcommon", "txnreplicator.test", "tstore.test",
}
UMBRELLAS = (
    "/stdafx.h", "/Common/Common.h", "/Common/CommonCore.h",
    "/ServiceModel/ServiceModel.h", "/Management/ImageModel/ImageModel.h",
    "/Transport/Transport.h", "/Federation/Federation.h", "/Hosting2/Hosting.h",
    "/Hosting2/Hosting.Internal.h", "/Hosting2/Hosting.Runtime.h",
    "/Hosting2/Hosting.Protocol.Internal.h", "/api/definitions/ApiDefinitions.h",
    "/api/wrappers/ApiWrappers.h", "/Reliability/Failover/common/Common.Stdafx.h",
    "/Reliability/Failover/common/Common.Internal.h",
    "/Reliability/Failover/Failover.stdafx.h", "/Reliability/Failover/Failover.Internal.h",
    "/Reliability/Failover/Failover.h",
    "/Reliability/Failover/fm/fm.public.h", "/Reliability/Failover/fm/FM.Internal.h",
    "/Reliability/Failover/ra/Ra.Stdafx.h",
    "/Reliability/Failover/ra/ra.public.h", "/Reliability/Failover/ra/RA.Internal.h",
    "/Reliability/Failover/ra/RATestHeaders.h",
    "/Reliability/LoadBalancing/common/Public.h",
    "/Reliability/LoadBalancing/PlacementAndLoadBalancingPublic.h",
    "/Reliability/Replication/Replication.h",
    "/Reliability/Replication/Replication.Public.h",
    "/Store/store.h", "/Store/RepairPolicy/RepairPolicy.h",
    "/Naming/naming.h", "/Naming/namingmessages.h",
    "/client/client.h", "/client/Client.Internal.h",
    "/client/ClientServerTransport/ClientServerTransport.external.h",
    "/query/Query.h", "/query/Query.Internal.h",
    "/Management/healthmanager/healthmanager.h", "/Management/ClusterManager/ClusterManager.h",
    "/ktllogger/ktlloggerX.h", "/data/utilities/Data.Utilities.Public.h",
    "/data/logicallog/LogicalLog.Public.h",
    "/data/txnreplicator/common/TransactionalReplicator.Common.Public.h",
    "/data/txnreplicator/common/TransactionalReplicator.Common.Internal.h",
    "/data/txnreplicator/logrecordlib/LogRecordLib.Public.h",
    "/data/txnreplicator/TransactionalReplicator.Public.h",
    "/data/reliableconcurrentqueue/ReliableConcurrentQueue.Public.h",
    "/cmake_pch.hxx", ".pch",
)


def check_map(build, obj):
    # Use Clang's actual requirements, including imports from headers and the
    # implicit primary interface dependency of a module implementation unit.
    scan_path = build / (obj + ".ddi")
    map_path = build / (obj + ".modmap")
    if not scan_path.is_file() or not map_path.is_file():
        yield f"{obj}: missing Clang scan or CMake module map; build the target first"
        return
    scan = json.loads(scan_path.read_text())
    mapping = map_path.read_text().splitlines()
    files = dict(line.removeprefix("-fmodule-file=").split("=", 1)
                 for line in mapping if line.startswith("-fmodule-file="))
    for rule in scan["rules"]:
        for requirement in rule.get("requires", []):
            name = requirement["logical-name"]
            if name not in files or not (build / files[name]).is_file():
                yield f"{obj}: missing compiled module mapping for {name}"
        for provider in rule.get("provides", []):
            name = provider["logical-name"]
            if not any(line.startswith("-fmodule-output=") and
                       (build / line.removeprefix("-fmodule-output=")).is_file() for line in mapping):
                yield f"{obj}: missing compiled interface for {name}"


def check_dependencies(build, objects):
    # Bound both Ninja's command line and the dependency listing held in memory.
    for start in range(0, len(objects), 64):
        batch = objects[start:start + 64]
        output = subprocess.check_output(["ninja", "-t", "deps", *batch], cwd=build, text=True)
        pending = set(batch)
        for record in output.strip().split("\n\n"):
            header, *dependencies = record.splitlines()
            obj = header.split(": ", 1)[0]
            pending.discard(obj)
            if not header.endswith("(VALID)"):
                yield f"{obj}: missing or stale Ninja dependencies"
            for path in dependencies:
                if path.endswith(UMBRELLAS):
                    yield f"{obj}: unexpected dependency on {path.strip()}"
        for obj in sorted(pending):
            yield f"{obj}: missing Ninja dependency record"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=Path("out/build/linux-dev"))
    build = parser.parse_args().build_dir
    commands = json.loads((build / "compile_commands.json").read_text())
    objects = []
    errors = []
    seen = set()
    for entry in commands:
        if Path(entry["file"]).suffix not in {".cpp", ".cc", ".cxx", ".cppm"}:
            continue
        target = re.search(r"CMakeFiles/([^/]+)\.dir/", entry["output"])
        scanned = ".modmap" in entry["command"]
        if target and target[1] in PCH_FREE:
            seen.add(target[1])
        elif not scanned:
            continue
        # Keep each compilation of shared sources, not just one per filename.
        obj = str((Path(entry["directory"]) / entry["output"]).relative_to(entry["directory"]))
        objects.append(obj)
        if "-include-pch" in entry["command"]:
            errors.append(f"{obj}: compiler command injects a PCH")
        if scanned:
            errors.extend(check_map(build, obj))

    for missing in sorted(PCH_FREE - seen):
        errors.append(f"{missing}: no native C++ compile commands")
    errors.extend(check_dependencies(build, objects))
    if errors:
        print(*errors, sep="\n", file=sys.stderr)
        return 1
    print(f"Checked module boundaries for {len(objects)} native objects.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
