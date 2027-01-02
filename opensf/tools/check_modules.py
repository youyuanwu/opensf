"""Check native module boundaries and PAL header usage after a complete linux-dev build."""

import argparse
from collections import Counter
import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

from check_platform import check_ktl_platform


OPENSF_ROOT = Path(__file__).resolve().parents[1]
PAL_ROOT = OPENSF_ROOT.parent / "src/prod/src/pal"
SDK_ABI = OPENSF_ROOT / "compat/sdk"
PREBUILT = OPENSF_ROOT.parent / "src/prod/src/prebuilt"
IDL_HEADERS = {
    "opensf." + path.stem.rstrip("_").lower() + (".internal" if path.stem.endswith("_") else ""): path.name
    for directory in ("sdk", "internal") for path in (PREBUILT / directory).glob("Fabric*.h")
    if path.name not in ("FabricTypes.h", "FabricTypes_.h")
}
IDL_PROVIDERS = {name.replace(".", "_") + "_module": name for name in IDL_HEADERS}
INTERNAL_IDL = {name for name in IDL_HEADERS if name.endswith(".internal")}
TYPE_INCLUDE = re.compile(
    r'^\s*#\s*include\s*[<"](?:ServiceModel/)?(?:PublicFabricTypes|InternalFabricTypes|FabricTypes_?)\.h[>"]',
    re.MULTILINE)
TYPE_PROVIDERS = {
    "opensf_fabrictypes_module": "FabricTypes.h",
    "opensf_fabrictypes_internal_module": "FabricTypes_.h",
}
PROVIDER_HEADERS = {target: IDL_HEADERS[name] for target, name in IDL_PROVIDERS.items()} | TYPE_PROVIDERS
SDK_MODULE_SOURCES = {
    str(OPENSF_ROOT / "modules" / (name + ".cppm"))
    for name in (
        "com", "common/com",
        "common/json/interfaces", "common/xml/interfaces", "data/runtime", "lease/types", "lease/api",
        "win32types", "win32/certificates", "win32/errors",
        "win32/records", "win32/scalars", "win32/security",
    )
}
MIDL_HEADERS = tuple("/" + header for header in PROVIDER_HEADERS.values())
RAW_IDL_HEADERS = tuple("/prebuilt/" + directory + "/" + header
                        for directory in ("sdk", "internal") for header in PROVIDER_HEADERS.values())
KTL_BASE_TARGETS = {"KtlFoundation", "ktlcore", "objects_ktlfull", "objects_ktlfile", "objects_ktltrace"}
KTL_PHYSICAL_TARGETS = {"KtlPhysicalLogModules", "KtlPhysicalLogFormat", "objects_KtlLoggerUser"}
KTL_RUNTIME_TARGETS = KTL_BASE_TARGETS | KTL_PHYSICAL_TARGETS | {"KtlLoggerModules", "KtlLoggerShimInternals"}
KTL_NATIVE_TESTS = {
    "KmUnitUser", "KtlTestMain", "KtlTraceTestMain", "KThreadPoolTest", "KTimerTest",
    "KBufferUserTests.exe", "KChecksumUserTests.exe", "KNodeTableUserTests.exe",
    "KHashTableUserTests.exe", "KMemChannelUserTests.exe", "KStringViewUserTests.exe",
    "KUriUserTests.exe", "KVariantUserTests.exe", "KVolumeNamespaceUserTests.exe",
    "KTimerAwaitableTest", "KThreadingTest", "KVolumeNamespaceTest", "KBlockFileTest",
    "KVolumeNamespaceLinuxTest", "KBlockFileLinuxTest", "KLogPathTest", "KtlLoggerInitTest",
}
KTL_HEADER_FREE_TARGETS = KTL_RUNTIME_TARGETS | KTL_NATIVE_TESTS | {
    "KTextTest", "objects_KtlLoggerShimUnify", "KtlLoggerShimUnifyTest", "objects_KtlLoggerInit"}
KTL_LEGACY = re.compile(r'/(?:ktl/src|ktllogger/sys)/legacy(?:/|[\s"]|$)')
KTL_PORTABLE_TARGETS = (KTL_RUNTIME_TARGETS - {"objects_ktltrace"}) | {
    "objects_KtlLoggerShimUnify", "objects_KtlLoggerInit", "OpenSFWorkerPool", "OpenSFTimerService", "opensf_utf16"}
KTL_LIBRARY_TARGETS = {*KTL_RUNTIME_TARGETS, "opensf_utf16", "SfWideString",
                       "OpenSFWorkerPool", "OpenSFTimerService", "opensf_stdexec_module",
                       "opensf_asio_module", "opensf_guid_module", "opensf_os_system_module", "opensf_os_module"}
SDK_FREE_TARGETS = {*KTL_LIBRARY_TARGETS, "OpenSF.Utf16.Test", "OpenSF.Synchronization.Test", "objects_KtlLoggerInit",
                    "opensf_json_module", "OpenSF.Json.Test",
                    "OpenSF.Guid.Test", "OpenSF.KtlFoundation.Test", "OpenSF.KtlCore.Test",
                    "opensf_cli11_module", "opensf_common_certificates_module", "OpenSF.Certificates.Test",
                    "opensf_tests_certificates_module", "OpenSF.OneboxCertificates",
                    "opensf_transport_authorization_module", "opensf_transport_credentials_module", "OpenSF.Credentials.Test",
                    "opensf_transport_binding_module", "opensf_transport_tls_module",
                    "objects_KtlLoggerShimUnify", "KtlLoggerShimUnifyTest",
                    "objects_LogicalLogNative", "OpenSF.LogicalLog.Test",
                    "objects_data_utilities_native", "objects_txnreplicator_common_native",
                    "objects_statemanager_native", "objects_LoggingReplicatorNative",
                    *KTL_NATIVE_TESTS,
                    "objects_serialization", "SerializationRoundTrip"}
SDK_MODULES_ONLY_TARGETS = {"objects_LogicalLog", "objects_data_utilities_formatting", "objects_LogRecordLib",
                           "objects_txnreplicator_common_transactions", "objects_statemanager_metadata",
                           "objects_LoggingReplicatorLog", "objects_LoggingReplicatorRecovery",
                           "objects_txnreplicator_monitoring", "objects_statemanager_dispatch",
                           "objects_TStoreCore", "objects_ReliableCollectionMetadata", "objects_KtlLoggerConstants"}
SDK_INTERNAL_TYPES_ONLY_TARGETS = {
    "objects_txnreplicator_backup", "objects_txnreplicator_settings",
    "objects_statemanager", "objects_LoggingReplicatorBackup",
    "objects_TransactionalReplicatorCore", "objects_TStoreProvider",
    "objects_ReliableConcurrentQueue", "objects_ReliableCollectionProviders",
}
SDK_HEADER_FREE_TARGETS = SDK_FREE_TARGETS | SDK_MODULES_ONLY_TARGETS | SDK_INTERNAL_TYPES_ONLY_TARGETS
STATE_MANAGER_CORE_TARGETS = {"objects_statemanager_native", "objects_statemanager_metadata"}
LOGGING_CORE_TARGETS = {"objects_LoggingReplicatorNative", "objects_LoggingReplicatorLog"}
STORAGE_ADAPTERS = {
    "objects_KtlLoggerNode": {"KtlLoggerConfig", "KtlLoggerNode", "SharedLogSettings"},
    "objects_kcomadapter": {"KComAdapter", "KComUtility", "AsyncCallInAdapter", "FabricAsyncContextBase",
                            "FabricAsyncServiceBase", "AsyncCalloutAdapter"},
    "objects_data_utilities": {"ComOperationData", "Partition", "StatusConverter", "StorageFile"},
    "objects_txnreplicator_common": {"IOperationDataStream", "OperationDataStream"},
    "objects_LoggingReplicator": {"IStateProvider", "StateProvider"},
    "objects_TransactionalReplicator": {
        "ComOperationDataStream", "ComProxyDataLossHandler", "ComProxyOperation", "ComProxyOperationDataStream",
        "ComProxyOperationStream", "ComProxyStateProvider2Factory", "ComProxyStateReplicator", "ComStateProvider",
        "ComTransactionalReplicator", "ComTransactionalReplicatorFactory", "RuntimeFolders",
    },
    "objects_ReliableCollectionRuntimeImpl": {
        "BackupCallbackHandler", "ConfigurationPackageChangeHandler", "DictionaryChangeHandler",
        "StateManagerChangeHandler", "ComStateProviderFactory", "CancellationTokenSourceCExports",
        "Helper", "StateProviderCExports", "StateProviderInfoInterop", "StoreKeyEnumeratorCExports",
        "StoreKeyValueEnumeratorCExports", "TestSettingsCExports", "TransactionCExports", "TStoreCExports",
        "ReliableConcurrentQueueCExports", "TransactionalReplicatorCExports", "StateProviderEnumeratorCExports",
        "ReliableCollectionRuntimeImpl", "ReliableCollectionRuntimeMock", "TransactionChangeHandler",
    },
}
TRANSACTION_CORE_TARGETS = {"objects_LogRecordLib", "objects_txnreplicator_common_native",
                            "objects_txnreplicator_common_transactions", *STATE_MANAGER_CORE_TARGETS,
                            *LOGGING_CORE_TARGETS}


# Catch incomplete build databases separately from the checks on every object.
REQUIRED_TARGETS = {
    "opensf_fabrictypes_module", "opensf_fabrictypes_internal_module", "opensf_win32types_module",
    "opensf_common_json_interfaces_module", "opensf_common_com_module", "opensf_lease_types_module",
    "opensf_lease_api_module",
    "opensf_common_com_config_module", "opensf_common_xml_interfaces_module", "opensf_data_runtime_module",
    "opensf_win32_scalars_module", "opensf_win32_errors_module", "opensf_win32_records_module",
    "opensf_win32_security_module", "opensf_win32_certificates_module",
    "OpenSF.DnsWire.Test", "OpenSF.DnsUdp.Test", "SfFormatting",
    "OpenSF.Win32Abi.Test", "KTextTest",
    *SDK_HEADER_FREE_TARGETS,
    "objects_Common", "objects_Common_Threadpool", "Common.Test", *IDL_PROVIDERS,
    "objects_servicemodel", "ServiceModel.Test", "FabricCommonStatic",
    "objects_ImageModel", "ImageModel.Test", "objects_LeaseAgent",
    "objects_Federation", "SfFederationRanges", "Federation.Test", "FederationLoopback.Test",
    "objects_Transport", "SfTransportModules", "Transport.Test", "OpenSF.TcpLoopback.Test",
    "objects_TcpServiceCommunication", "SfTcpProtocol", "TcpServiceCommunication.Test",
    "Hosting2", "Hosting2.Test", "objects_ApiWrappers", "SfApiModules",
    "SfComponentModules", "SfHostingGuest", "SfHostingNetwork", "FabricHost",
    "objects_DnsServiceConfig", "FabricDnsService",
    "objects_ResourceMonitorConfig", "objects_FailoverCommon",
    "objects_Failover", "objects_FailoverFM", "FM.Test", "objects_FailoverRA", "RA.Test",
    "objects_LoadBalancingCommon", "objects_LoadBalancing", "LoadBalancing.Test",
    "objects_replication", "SfReplicationModules", "Replication.Test", "objects_store", "SfStoreRuntime",
    "objects_store_repairpolicy",
    "objects_NamingCommon", "objects_StoreService", "objects_EntreeService", "Naming.Test",
    "objects_ClientServerTransport", "objects_Client", "Client.Test",
    "objects_Query", "objects_HealthManager", "objects_ClusterManager",
    "SfDataDiagnostics",
    *STORAGE_ADAPTERS, "objects_data_testcommon",
    "objects_txnreplicator_testcommon", "txnreplicator.test", "tstore.test",
    "objects_Lease", "objects_ApiDefinitions", "objects_SystemServices",
    "objects_ImageStore", "ImageStore.Test", "objects_FileStoreService",
    "objects_ManagementRepairManager", "objects_TestHooks", "objects_AadWrapperServer",
    "objects_NetworkInventoryManager", "objects_DnsService", "objects_ResourceManager",
    "objects_CentralSecretService",
    "objects_ServiceGroup", "ServiceGroup.Test", "Lease.Test", "SfTestHost", "SfServiceHost",
    "objects_Communication", "objects_FabricGateway", "objects_FabricNode",
    "objects_ManagementCommon", "objects_ManagementSubsystem", "ClusterManager.SingleNode.Test",
    "objects_FaultAnalysisService", "objects_UpgradeOrchestrationService",
    "objects_InfrastructureService", "objects_TokenValidationService",
    "objects_Testability", "Testability.Test",
    "FabricClient", "objects_FabricRuntime", "FabricGateway.Test", "FabricNode.Test",
}
PCH_FILES = ("/cmake_pch.hxx", "/cmake_pch.h", ".pch", ".gch")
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
    "/Management/FileStoreService/FileStoreService.h", "/Management/ImageStore/ImageStore.h",
    "/Management/RepairManager/RepairManager.h", "/Management/RepairManager/RepairManager.External.h",
    "/Management/ResourceManager/ResourceManager.h",
    "/Management/CentralSecretService/CentralSecretService.h",
    "/systemservices/SystemServices.Service.h", "/systemservices/SystemServices.Fabric.h",
    "/systemservices/SystemServices.Messages.h",
    "/Hosting2/Hosting.FabricHost.h", "/Reliability/Reliability.h",
    "/Management/Common/ManagementCommon.h",
    "/Management/FaultAnalysisService/FaultAnalysisService.h",
    "/Management/UpgradeOrchestrationService/UpgradeOrchestrationService.h",
    "/Management/infrastructureservice/InfrastructureService.h",
    "/Management/TokenValidationService/TokenValidationService.h",
)
FORBIDDEN = PCH_FILES + UMBRELLAS + (
    "/Common/IntegerTypes.h",
    "/ServiceModel/PublicFabricTypes.h", "/ServiceModel/InternalFabricTypes.h",
    "/evntprov.h", "/perflib.h", "/winperf.h", "/compat/sdk/security.h", "/windef.h",
    "/compat/sdk/bldver.h", "/compat/sdk/Shlwapi.h", "/compat/sdk/synchapi.h",
    "/compat/sdk/winbase.h", "/compat/sdk/wincon.h", "/compat/sdk/winsvc.h",
    "/ktlevents.um.h", "/ktlpal.h", "/paldef.h", "/palundef.h", "/palhandle.h", "/KInterlocked.h",
    "/KtlRecords.h", "/kavltree.h", "/ksocket.h", "/kserial.h", "/dbghelp.h", "/winsock2.h", "/FileFlags.h",
    "/ktl/src/inc/KtlStatus.h", "/ktl/src/inc/KGuid.h", "/ktl/src/inc/KTypes.h",
    "/ktl/src/inc/kallocator.h", "/ktl/src/inc/ktags.h",
    "/ktl/src/inc/karray.h", "/ktl/src/inc/kdelegate.h", "/ktl/src/inc/KLinkList.h",
    "/ktl/src/inc/knodelist.h", "/ktl/src/inc/knodetable.h", "/ktl/src/inc/kPriorityQueue.h", "/ktl/src/inc/kqueue.h",
    "/ktl/src/inc/kevent.h", "/ktl/src/inc/kmemchannel.h",
    "/ktl/src/inc/KtlCoreAllocator.h", "/ktl/src/inc/KtlSystemCoreImp.h",
    "/ktl/src/inc/kbuffer.h", "/ktl/src/inc/kiobuffer.h", "/ktl/src/inc/kchecksum.h",
    "/ktl/src/inc/KtlUtf.h", "/ktl/src/inc/kstringview.h", "/ktl/src/inc/kstringview.proto.h",
    "/ktl/src/inc/kwstring.h", "/ktl/src/src/kstringview.proto.cpp",
    "/ktl/src/inc/kuri.h", "/ktl/src/inc/khashtable.h", "/ktl/src/inc/kdatetime.h",
    "/ktl/src/inc/KtlTime.h", "/ktl/src/src/KtlNumber.h",
    "/ktl/src/inc/KDom.h", "/ktl/src/inc/kdompath.h", "/ktl/src/inc/kvariant.h",
    "/ktl/src/inc/KStreams.h", "/ktl/src/inc/KXmlParser.h",
    "/ktl/src/inc/KtlTrackedMutex.h", "/ktl/src/inc/kthreadpool.h",
    "/ktl/src/inc/KAsyncContext.h", "/ktl/src/inc/KAsyncLock.h", "/ktl/src/inc/KResumable.h",
    "/ktl/src/inc/KAsyncEvent.h", "/ktl/src/inc/ksynchronizer.h",
    "/ktl/src/inc/KTimer.h", "/ktl/src/inc/KAsyncService.h",
    "/ktl/src/inc/KAsyncQueue.h", "/ktl/src/inc/KQuotaGate.h", "/ktl/src/inc/kdeferredcall.h",
    "/ktl/src/inc/krtt.h", "/ktl/src/inc/KTpl.h",
    "/ktl/src/inc/kblockfile.h", "/ktl/src/inc/KBlockDevice.h", "/ktl/src/inc/kvolumenamespace.h",
    "/ktl/src/inc/kstream.h", "/ktl/src/inc/kfilestream.h", "/ktl/src/inc/KtlFileStatus.h",
    "/ktl/src/src/BlockFileBackend.h",
    "/ktl/src/inc/KtlSystem.h", "/ktl/src/inc/kinstrumentop.h", "/ktl/src/inc/KTraceEvents.h",
    "/ktl/src/inc/kfinally.h", "/ktl/src/inc/KtlWinError.h",
    "/ktl/src/inc/KtlAbi.h", "/ktl/src/inc/KtlCompiler.h", "/ktl/src/inc/ktlcommon.h",
    "/ktl/src/logger/inc/KtlPhysicalLog.h", "/ktl/src/logger/inc/KtlLogPath.h",
    "/ktl/src/logger/inc/PhysLogStream.h", "/ktl/src/logger/inc/PhysLogContainer.h",
    "/ktl/src/logger/inc/PhysLogManager.h",
    "/InternalKtlLogger.h", "/KtlLogRecovery.h",
    "/ktllogger/sys/inc/ktllogger.h", "/ktllogger/sys/inc/KLogicalLog.h",
    "/ktllogger/ktlloggerktl.h",
    "/ktlshim/servicewrapper.h", "/ktlshim/MBInfoAccess.h",
    "/ktlshim/KtlLogShimKernel.h", "/ktlshim/GlobalObj.h", "/ktlshim/shimkm.h",
    "/ktlshim/FileObjectTable.h", "/ktlshim/minmax.h",
    "/ktl/src/tools/tests/kstringview/KStringViewTests.proto.cpp",
    "/ktl/src/inc/kbitmap.h", "/ktl/src/inc/klookaside.h", "/ktl/src/inc/kdgrammeta.h", "/ktl/src/inc/KTextFile.h",
    "/ktl/src/inc/kcachedblockfile.h", "/ktl/src/inc/kreadcache.h", "/ktl/src/inc/krangelock.h",
    "/ktlshim/KtlLogMarshal.h", "/ktlshim/DevIoUmKm.h", "/ktlshim/KtlLogShimUser.h",
    "/strsafe.h", "/intsafe.h", "/IntrusiveLinks.h", "/IoBuffers.Windows.h", "/compat/sdk/SdkMacros.h",
    "/compat/sdk/Overlapped.h", "/compat/sdk/GuidComparison.h", "/compat/sdk/ntstatus.h",
    "/compat/sdk/ntdef.h", "/Common/ntincludes.h",
    "/ktl/src/inc/knt.h", "/ktl/src/inc/ksemaphore.h", "/ktl/src/inc/kthread.h", "/ktl/src/inc/kspinlock.h",
    "/kxm/user/inc/KXMApi.h", "/kxm/user/inc/KxmDevice.h", "/kxm/user/inc/KxmCompletionQueue.h",
    "/kxm/common/KUShared.h", "/kxm/common/KxmRequest.h", "/kawipc.h", "/KtlIpcSocket.h",
)
SDK_IMPORTS = {
    **{name: ("/sdk-imports/" + header,) for name, header in IDL_HEADERS.items()},
    "opensf.api.agents": ("/api/wrappers/ComAgentTypes.h",),
    "opensf.api.client": ("/api/wrappers/ComInternalClientResultTypes.h",),
    "opensf.api.store": (),
    "opensf.api.transactions": (),
    "opensf.common.com": ("/Common/ComBaseImports.h",),
    "opensf.common.com.config": (),
    "opensf.common.json.interfaces": ("/Common/JsonBackend.h",),
    "opensf.common.xml.interfaces": ("/Common/XmlImports.h",),
    "opensf.data.runtime": ("/ReliableCollectionRuntimeImpl/RuntimeApiTypes.h",),
    "opensf.failover.ra.contracts": ("/Failover/ra/ComProxyTypes.h",),
    "opensf.fabricruntime.contracts": ("/Common/ComImports.h",),
    "opensf.fabrictypes": ("/sdk-imports/FabricTypes.h", "/ServiceModel/NodeIdInterop.h", "/Common/VariableArgument.h",
                           "/Common/X509StoreLocation.h", "/Common/X509FindType.h", "/Common/SecurityConfig.h"),
    "opensf.fabrictypes.internal": ("/sdk-imports/FabricTypes_.h",),
    "opensf.lease.types": ("/LeaseAgent/LeaseAgent.h", "/Lease/LeaseLayerTestCommon.h"),
    "opensf.lease.api": ("/Lease/linux/LeaseTypes.h", "/LeaseAgent/DummyLeaseDriver.h"),
    "opensf.replication.contracts": ("/Replication/ComReplicatorTypes.h",),
    "opensf.replication.operations": ("/Replication/OperationTypes.h",),
    "opensf.replication.proxies": ("/Replication/RuntimeTypes.h",),
    "opensf.win32.scalars": (),
    "opensf.win32.errors": (),
    "opensf.win32.records": ("/Common/DesktopHandle.h", "/Common/WorkstationHandle.h"),
    "opensf.win32.security": ("/Common/Sid.h",),
    "opensf.win32.certificates": ("/Common/CommonName.h", "/Common/X509FindSubjectAltName.h"),
    "opensf.win32types": ("/Common/DateTimeInterop.h", "/Common/Guid.h", "/Common/VariableArgument.h"),
}
SDK_IMPORTS["opensf.fabricclient"] += ("/api/wrappers/ComClientResultTypes.h",)
SDK_IMPORTS["opensf.fabricclient.internal"] += ("/DnsService/include/DnsComImports.h",)
SDK_IMPORTS["opensf.fabricruntime.internal"] += ("/txnreplicator/ReplicatorTypes.h", "/Store/TSReplicaTypes.h")
NATIVE_VALUES = (
    "/Common/BigInteger.cpp", "/Common/DateTime.cpp", "/Common/FabricConstants.cpp",
    "/Common/LargeInteger.cpp", "/Common/Random.cpp", "/Common/SequenceNumber.cpp",
    "/Common/Stopwatch.cpp", "/Common/StopwatchTime.cpp", "/Common/TimeSpan.cpp",
    "/common/NativeValues.Test.cpp", "/ktl/KStatusInterop.cpp",
)
DATAGRAM_INTERFACE_OBJECTS = (
    "/IDatagramTransport.cpp.o", "/UnreliableTransport.cpp.o",
    "/ClientServerTcpTransport.cpp.o", "/ClientServerPassThroughTransport.cpp.o",
    "/ReplicationDemuxer.cpp.o", "/failover/messages.cppm.o",
)
LINUX_CERTIFICATE_OBJECTS = (
    "/SubjectName.cpp.o", "/Thumbprint.cpp.o", "/objects_Common.dir/__/Types.cpp.o",
    "/ClientConnectionManager.cpp.o", "/EntreeServiceProxy.cpp.o", "/common/OpenSsl.Test.cpp.o",
)
REPLICATION_CONTRACT_ADAPTERS = (
    "ComOperationDataAsyncEnumerator.cpp", "ComOperationStream.", "ComProxyAsyncEnumOperation.cpp",
    "ComProxyStateProvider.cpp", "ComReplicator.", "ComReplicatorFactory.cpp", "EnumOperators.cpp",
)
REPLICATION_ADAPTERS = REPLICATION_CONTRACT_ADAPTERS + (
    "ComFromBytesOperation.cpp", "ComOperation.cpp", "ComProxyStatefulServicePartition.cpp",
    "ComUserDataOperation.cpp", "CopyContextReceiver.cpp",
)
STORE_INTERNAL_ADAPTERS = {
    "KeyValueStoreReplica.cpp", "ReplicatedStore.cpp", "ReplicatedStore.TransactionReplicator.cpp",
    "TSChangeHandler.cpp", "TSLocalStore.cpp", "TSReplicatedStore.cpp", "TSUnitTestStore.cpp",
}
NATIVE_REPLICA_TARGETS = {
    "objects_StoreService", "objects_HealthManager", "objects_ClusterManager",
    "objects_ManagementRepairManager", "objects_CentralSecretService",
}
TRANSACTION_RUNTIME_FIXTURES = {
    "TestAsyncOnDataLossContext.cpp", "TestComProxyDataLossHandler.cpp", "TestComStateProviderFactory.cpp",
}
XML_IMPLEMENTATIONS = (
    "/opensf/modules/common/xml.cppm", "/Common/XmlReader.cpp", "/Common/XmlWriter.cpp",
    "/Common/ComProxyXmlLiteReader.cpp", "/Common/ComProxyXmlLiteWriter.cpp",
    "/Common/XmlLiteReader.Linux.cpp", "/Common/XmlLiteWriter.Linux.cpp",
)


def native_replication(target, source):
    if target == "objects_replication":
        return not Path(source).name.startswith(REPLICATION_ADAPTERS)
    return source.endswith(("/Replication/BatchedHealthReporter.Test.cpp", "/Replication/SecondaryTraceHandler.Test.cpp",
                            "/Store/ReplicatedStoreSettings.cpp", "/replication/NativeQueueTransport.Test.cpp"))


def check_map(build, obj, tracked_imports, target, module_files):
    # Use Clang's actual requirements, including imports from headers and the
    # implicit primary interface dependency of a module implementation unit.
    scan_path = build / (obj + ".ddi")
    map_path = build / (obj + ".modmap")
    if not scan_path.is_file() or not map_path.is_file():
        yield f"{obj}: missing Clang scan or CMake module map; build the target first"
        return
    scan = json.loads(scan_path.read_text())
    mapping = shlex.split(map_path.read_text())
    files = {}
    for flag in mapping:
        if not flag.startswith("-fmodule-file="):
            continue
        name, path = flag.removeprefix("-fmodule-file=").split("=", 1)
        files[name] = path
        previous = module_files.setdefault(name, path)
        if previous != path:
            yield f"{obj}: conflicting compiled interfaces for {name}: {previous} and {path}"
    internal = files.keys() & INTERNAL_IDL
    if "opensf.ktllogger.initialization" in files and target not in (
            "objects_KtlLoggerInit", "objects_KtlLoggerNode", "KtlLoggerInitTest"):
        yield f"{obj}: SF logger initialization must stay private to the node and its test"
    if target in KTL_BASE_TARGETS and "opensf.ktl.physical_log" in files:
        yield f"{obj}: the base KTL runtime must not import the physical logger"
    if target in KTL_BASE_TARGETS | KTL_PHYSICAL_TARGETS and files.keys() & {
            "opensf.ktl.logger", "opensf.ktl.logical_log"}:
        yield f"{obj}: KTL runtime and physical logging must not import the shim"
    if target not in ("KtlLoggerShimInternals", "objects_KtlLoggerShimUnify") and not (
            target == "KtlLoggerShimUnifyTest" and obj.endswith(("/KLoggerShimTest.cpp.o", "/KLoggerInternals.Test.cpp.o"))):
        private_shim = {name for name in files if name.startswith("opensf.ktl.logger.")}
        if private_shim:
            yield f"{obj}: private shim modules exposed to consumer: {sorted(private_shim)}"
    if target != "objects_KtlLoggerUser":
        private_log = {name for name in files if name.startswith("opensf.ktl.physical_log.")}
        if target == "KtlPhysicalLogFormat" or (target == "KLogPathTest" and obj.endswith("/KLogPathTest.cpp.o")):
            private_log.discard("opensf.ktl.physical_log.format")
        if private_log:
            yield f"{obj}: private physical log modules exposed to consumer: {sorted(private_log)}"
    if target != "objects_ktlfull":
        private_ktl = files.keys() & {"opensf.ktl.file_backend", "opensf.ktl.numbers", "opensf.ktl.win_error"}
        if private_ktl:
            yield f"{obj}: private KTL implementation modules exposed to consumer: {sorted(private_ktl)}"
    if target in IDL_PROVIDERS:
        name = IDL_PROVIDERS[target]
        provided = [item["logical-name"] for rule in scan["rules"] for item in rule.get("provides", [])]
        if provided != [name]:
            yield f"{obj}: expected IDL module {name}, found {provided}"
        if name not in INTERNAL_IDL and (internal or "opensf.fabrictypes.internal" in files):
            yield f"{obj}: public IDL depends on internal SDK declarations"
    if internal and target in ("OpenSF.Com.Test", "objects_kcomadapter", "SfStoreRuntime"):
        yield f"{obj}: public COM consumer depends on internal IDL: {sorted(internal)}"
    if "opensf.lease.api" in files and target not in ("objects_Lease", "objects_LeaseAgent", "Lease.Test"):
        yield f"{obj}: use opensf.lease.types outside the driver and Lease API adapters"
    if "opensf.fabricruntime.internal" in files and target in (
            "objects_store", "objects_txnreplicator_common",
            "objects_txnreplicator_testcommon", "txnreplicator.test", "objects_data_utilities"):
        source = Path(obj).stem
        store = target == "objects_store" and source in STORE_INTERNAL_ADAPTERS
        fixture = target == "objects_txnreplicator_testcommon" and source in TRANSACTION_RUNTIME_FIXTURES
        test = target == "txnreplicator.test" and source in (
            "ComTransactionalReplicator.Test.cpp", "TransactionalReplicator.Test.cpp",
            "TransactionalReplicatorSettings.Test.cpp")
        if not (store or fixture or test):
            yield f"{obj}: unexpected dependency on internal storage contracts"
    if "opensf.fabriccommon.internal" in files and target in ("objects_Common", "Common.Test") and not obj.endswith((
            "/AssertWF.cpp.o", "/ComConfigStore.cpp.o", "/ComProxyConfigStore.cpp.o", "/ComUtility.cpp.o",
            "/ErrorCode.cpp.o", "/ProcessUtility.cpp.o", "/Config.Test.cpp.o")):
        yield f"{obj}: unexpected dependency on internal Common contracts"
    if target == "objects_ImageModel" and "opensf.fabriccommon.internal" in files and not Path(obj).name.startswith("Com"):
        yield f"{obj}: layout code depends on COM contracts"
    if "opensf.api.client" in files and not obj.endswith((
            "/ComFabricClient.cpp.o", "/LocationChangeCallbackAdapter.cpp.o", "/ComQueryResult.cpp.o",
            "/ComResolvedServicePartitionResult.cpp.o", "/ComGetAclResult.cpp.o",
            "/ComComposeDeploymentUpgradeProgressResult.cpp.o", "/ComGetComposeDeploymentStatusListResult.cpp.o")):
        yield f"{obj}: unexpected dependency on internal client contracts"
    if target == "objects_DnsService" and files.keys() & (IDL_HEADERS.keys() | {"opensf.common.com"}) and not (
            "/Fabric/" in obj or obj.endswith(("/DnsHealthMonitor.cpp.o", "/DnsService.cpp.o"))):
        yield f"{obj}: DNS network code depends on Fabric COM contracts"
    if target in ("objects_DnsService", "FabricDnsService") and internal - {"opensf.fabricclient.internal"}:
        yield f"{obj}: DNS depends on internal SDK interfaces other than FabricClient"
    if obj.endswith(("/NativeQueueTransport.Test.cpp.o", "/Replicator.ChangeRoleAsyncOperation.cpp.o",
                     "/replication/engine.cppm.o")) and "opensf.replication.operations" in files:
        yield f"{obj}: native replication interfaces depend on COM operations"
    if "opensf.replication.contracts" in files or (
            "opensf.fabricruntime.internal" in files and target in ("objects_replication", "Replication.Test")):
        adapter = target == "objects_replication" and Path(obj).name.startswith(REPLICATION_CONTRACT_ADAPTERS)
        fixture = target == "Replication.Test" and obj.endswith((
            "/ComTestStateProvider.cpp.o", "/ComProxyTestReplicator.cpp.o",
            "/PublicApi.Test.cpp.o", "/ReplicatorSettings.Test.cpp.o"))
        if not (adapter or fixture):
            yield f"{obj}: unexpected dependency on internal replication contracts"
    if obj.endswith("/filestore/NativeRecords.Test.cpp.o") and "opensf.store.runtime" in files:
        yield f"{obj}: FileStore records depend on the Store runtime module"
    if "opensf.store.runtime" in files and obj.endswith((
            "/TSReplicatedStoreSettings.cpp.o", "/KtlLoggerConfig.cpp.o", "/SharedLogSettings.cpp.o")):
        yield f"{obj}: settings depend on the Store runtime module"
    if target in SDK_HEADER_FREE_TARGETS:
        allowed = set() if target in SDK_FREE_TARGETS else {"opensf.fabrictypes", "opensf.win32types"}
        if target in SDK_INTERNAL_TYPES_ONLY_TARGETS:
            allowed.add("opensf.fabrictypes.internal")
        # CMake maps the path provider's dependencies, but storage must not import them itself.
        if target not in SDK_FREE_TARGETS and "opensf.data.paths" in files:
            direct = {item["logical-name"] for rule in scan["rules"] for item in rule.get("requires", [])}
            if "opensf.data.paths" in direct:
                allowed.update({"opensf.win32.errors", "opensf.win32.records"} - direct)
        for name in files.keys() & ((SDK_IMPORTS.keys() | {"opensf.com"}) - allowed):
            yield f"{obj}: unexpected SDK module dependency on {name}"
    for rule in scan["rules"]:
        for requirement in rule.get("requires", []):
            name = requirement["logical-name"]
            if target == "objects_ApiWrappers" and name == "opensf.fabricclient" and internal and obj.endswith(".cpp.o"):
                yield f"{obj}: public client result depends on internal IDL"
            if name in tracked_imports:
                tracked_imports[name].add(obj)
            if name not in files or not (build / files[name]).is_file():
                yield f"{obj}: missing compiled module mapping for {name}"
        for provider in rule.get("provides", []):
            name = provider["logical-name"]
            if not any(line.startswith("-fmodule-output=") and
                       (build / line.removeprefix("-fmodule-output=")).is_file() for line in mapping):
                yield f"{obj}: missing compiled interface for {name}"


LEGACY_INTEGER = re.compile(r"\b(?:uint|u?int(?:16|32|64))\b")
LEGACY_BYTE_BUFFER = re.compile(
    r"\b(?:vector|span|bique|BiqueRange)\s*<\s*(?:const\s+)?"
    r"(?:(?:::|Common::)?byte|BYTE|UCHAR|unsigned\s+char|(?:std::)?uint8_t)\b")
USING_NAMESPACE_STD = re.compile(r"\busing\s+namespace\s+(?:::\s*)?std\s*;")
STD_NAME = re.compile(r"\bstd\s*::")
STD_IMPORT = re.compile(r"\bimport\s+std\s*;")
MODULE_DECLARATION = re.compile(r"^\s*(?:export\s+)?module\s+[\w.:]+\s*;", re.MULTILINE)
COMMENTS_AND_LITERALS = re.compile(
    r'//(?:\\\n|[^\n])*|/\*.*?\*/|R"([^\s()\\]{0,16})\(.*?\)\1"|"(?:\\.|[^"\\\n])*"|'
    r"(?<!\d)'(?:\\.|[^'\\\n])+'", re.DOTALL)


def check_native_names(path):
    text = path.read_text(encoding="utf-8-sig", errors="replace")
    implementation = path.suffix in (".cpp", ".cppm", ".cc", ".cxx")
    if not (LEGACY_INTEGER.search(text) or LEGACY_BYTE_BUFFER.search(text)
            or ("std" in text and (implementation or "namespace" in text))):
        return
    # Keep line numbers for diagnostics, including after multiline comments.
    code = COMMENTS_AND_LITERALS.sub(lambda match: " " + "\n" * match[0].count("\n"), text)
    for match in USING_NAMESPACE_STD.finditer(code):
        line = code.count("\n", 0, match.start()) + 1
        yield f"{path}:{line}: qualify standard library names with std:: instead of using namespace std"
    for match in LEGACY_BYTE_BUFFER.finditer(code):
        line = code.count("\n", 0, match.start()) + 1
        yield f"{path}:{line}: use std::byte for native binary buffers"
    if implementation:
        # Textual dependencies in the global module fragment precede any named-module imports.
        declaration = MODULE_DECLARATION.search(code)
        body = code[declaration.end():] if declaration else code
        if STD_NAME.search(body) and not STD_IMPORT.search(body):
            yield f"{path}: use 'import std;' for standard library names and enable target module scanning"
    for line, content in enumerate(code.splitlines(), 1):
        for name in LEGACY_INTEGER.findall(content):
            replacement = "unsigned int" if name == "uint" else f"std::{name}_t"
            yield f"{path}:{line}: retired integer alias {name}; use {replacement}"


def check_dependencies(build, objects, pal_counts, native_values, serialization_importers, snapshot):
    pal_prefixes = (str(PAL_ROOT) + "/", os.path.relpath(PAL_ROOT, build) + "/")
    abi_prefixes = (str(SDK_ABI) + "/", os.path.relpath(SDK_ABI, build) + "/")
    native_files = set()
    portable_ktl_files = set()
    # Bound both Ninja's command line and the dependency listing held in memory.
    names = list(objects)
    for start in range(0, len(names), 64):
        batch = names[start:start + 64]
        output = subprocess.check_output(["ninja", "-t", "deps", *batch], cwd=build, text=True)
        pending = set(batch)
        # Ninja omits the blank separator after "deps not found". A new
        # unindented header always starts a new object, even in partial builds.
        for record in re.split(r"\n+(?=\S)", output.strip()):
            header, *dependencies = record.splitlines()
            obj = header.split(": ", 1)[0]
            pending.discard(obj)
            if not header.endswith("(VALID)"):
                yield f"{obj}: missing or stale Ninja dependencies"
                if header.endswith(": deps not found"):
                    continue
            target, source, forbidden, sdk_include = objects[obj]
            native_files.add(source)
            if target in KTL_PORTABLE_TARGETS and not source.endswith(("/IUnknown.Linux.cpp", "/wc16.c")):
                portable_ktl_files.add(source)
                portable_ktl_files.update(path.strip() for path in dependencies)
            if obj in serialization_importers and (
                    "/Common/FabricSerialization.h" not in record or target in (
                        "objects_Common", "OpenSF.SerializationFields.Test") or obj.endswith((
                            "/Uri.Test.cpp.o", "/NamingUri.Test.cpp.o", "/VersionRangeCollection.test.cpp.o"))):
                forbidden += ("/ktl.h", "/ktl/src/inc/kstatus.h")
            raw = [Path(path.strip()).name for path in dependencies if "/sdk-imports/midl-" in path]
            midl = PROVIDER_HEADERS.get(target)
            expected = ["midl-" + midl] if midl else []
            if raw != expected:
                yield f"{obj}: expected MIDL headers {expected}, found {raw}"
            if not midl and "/sdk-imports/" in record:
                yield f"{obj}: SDK overlay dependency outside an IDL provider"
            if target != "opensf_lease_api_module":
                forbidden += ("/Lease/inc/public/leaselayerpublic.h",)
                if target != "opensf_lease_types_module":
                    forbidden += ("/Lease/inc/public/leaselayerinc.h",)
            if target != "objects_Lease" and not source.endswith("/lease/LeaseWire.Linux.Test.cpp"):
                forbidden += ("/Lease/linux/leaselayerio.h", "/Lease/linux/LeasLayr.h")
            if "/compat/sdk/windows.h" in record and "/compat/sdk/rpc.h" not in record:
                if target not in ("opensf_lease_api_module", "opensf_win32_records_module"):
                    yield f"{obj}: windows.h outside RPC, lease and the record provider"
            if "/compat/sdk/sal.h" in record and "/compat/sdk/FabricAbi.h" not in record:
                yield f"{obj}: SAL annotations outside an SDK ABI boundary"
            if "/compat/sdk/winnt.h" in record and target != "opensf_win32_security_module":
                yield f"{obj}: winnt.h outside the security provider"
            iid = target in ("objects_FabricUUID", "objects_InternalFabricUUID") and source.endswith("_i.c")
            if ("/compat/sdk/rpc.h" in record or "/compat/sdk/rpcndr.h" in record) and not (midl or iid):
                yield f"{obj}: RPC headers outside SDK providers and MIDL IID definitions"
            if ("/compat/sdk/wtypes.h" in record and target not in TYPE_PROVIDERS
                    and target != "opensf_win32_records_module"):
                yield f"{obj}: wtypes.h outside generated SDK types and record provider"
            uses_pal = False
            uses_sdk = False
            sdk_header_free = not (midl or iid or source in SDK_MODULE_SOURCES)
            transport_provider = obj.endswith(("/common/components.cppm.o", "/servicemodel/security.cppm.o"))
            for path in dependencies:
                if "/legacy/" in path and KTL_LEGACY.search(path):
                    yield f"{obj}: unexpected legacy KTL dependency: {path.strip()}"
                if path.endswith((".h", ".hpp", ".inl")):
                    native_files.add(path.strip())
                if target in KTL_LIBRARY_TARGETS and ("/src/prod/src/" in path or "/src/prod/shared/" in path):
                    yield f"{obj}: KTL library depends on Service Fabric: {path.strip()}"
                if (target in KTL_HEADER_FREE_TARGETS and "/ktl/src/inc/" in path
                        and not (source.endswith("/ktl/status.cppm") and path.endswith("/KtlStatus.def"))):
                    yield f"{obj}: KTL runtime must not depend on {path.strip()}"
                if (target in ("objects_serialization", "SerializationRoundTrip")
                        or obj.endswith("/common/serialization.cppm.o")) and "/ktl/src/inc/" in path:
                    yield f"{obj}: serialization must import KTL Core instead of including {path.strip()}"
                if target == "SfComponentModules" and "/Hosting2/" in path:
                    yield f"{obj}: shared component interface depends on Hosting2: {path.strip()}"
                if transport_provider and "/Transport/" in path:
                    yield f"{obj}: shared interface depends on Transport: {path.strip()}"
                if path.endswith(forbidden):
                    yield f"{obj}: unexpected dependency on {path.strip()}"
                if not uses_sdk and path.lstrip().startswith(abi_prefixes):
                    uses_sdk = True
                    if sdk_header_free:
                        yield f"{obj}: unexpected SDK ABI dependency on {path.strip()}"
                if not uses_pal and path.lstrip().startswith(pal_prefixes):
                    uses_pal = True
                    if not snapshot or obj in native_values:
                        yield f"{obj}: unexpected PAL dependency on {path.strip()}"
            if uses_pal:
                pal_counts[target] += 1
            if sdk_include and not uses_sdk:
                yield f"{obj}: unused SDK include directory in native compiler command"
        for obj in sorted(pending):
            yield f"{obj}: missing Ninja dependency record"

    for name in sorted(portable_ktl_files):
        path = (build / name).resolve()
        if path.is_relative_to(OPENSF_ROOT) or path.is_relative_to(OPENSF_ROOT.parent / "src/prod"):
            yield from check_ktl_platform(path)

    for name in sorted(native_files):
        path = (build / name).resolve()
        if path.suffix == ".c" or path.is_relative_to(PREBUILT) or path.is_relative_to(SDK_ABI):
            continue
        if path.is_relative_to(OPENSF_ROOT) or path.is_relative_to(OPENSF_ROOT.parent / "src/prod"):
            yield from check_native_names(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=Path("out/build/linux-dev"))
    parser.add_argument("--snapshot-pal-headers", action="store_true",
                        help="print nonzero PAL header counts by target instead of rejecting them")
    args = parser.parse_args()
    build = args.build_dir
    commands = json.loads((build / "compile_commands.json").read_text())
    objects = {}
    scanned = 0
    errors = []
    seen = set()
    tracked_imports = {name: set() for name in (
        *SDK_IMPORTS, "opensf.common.serialization", "opensf.common.json", "opensf.common.components")}
    module_files = {}
    native_values = set()
    for entry in commands:
        # PCHs are forbidden even on new targets and sources without module scans.
        obj = str((Path(entry["directory"]) / entry["output"]).relative_to(entry["directory"]))
        command = entry["command"]
        if KTL_LEGACY.search(command):
            errors.append(f"{obj}: legacy KTL directory in native compiler command")
        if obj.endswith(PCH_FILES) or any(flag in command for flag in (
                "-include-pch", "-emit-pch", "cmake_pch.")):
            errors.append(f"{obj}: compiler command uses a PCH")
        # CMake lists the unused std.compat interface even when no source imports it.
        if obj.endswith(".bmi") and Path(entry["file"]).name == "std.compat.cppm" and not (build / obj).is_file():
            continue
        # Keep each compilation of shared sources, not just one per filename.
        forbidden = FORBIDDEN
        match = re.search(r"CMakeFiles/([^/]+)\.dir/", obj)
        if not match:
            errors.append(f"{obj}: cannot identify CMake target")
            continue
        target = match[1].partition("@synth_")[0]
        seen.add(target)
        if target in KTL_LIBRARY_TARGETS:
            forbidden += ("/ktl/src/inc/itransport.h", "/ktl/src/inc/kmessageport.h")
        if target in KTL_HEADER_FREE_TARGETS:
            forbidden += ("/ktl/src/tools/inc/KmUser.h", "/ktl/src/tools/inc/CommandLineParser.h")
        if target in SDK_FREE_TARGETS or target in ("KCoreTest", "KTextTest"):
            forbidden += ("/ktl/src/inc/ktrace.h",)
        if (target in KTL_HEADER_FREE_TARGETS or target == "OpenSF.KtlCore.Test"
                or obj.endswith(("/ktl/KTextModule.Test.cpp.o", "/ktl/KDomModule.Test.cpp.o",
                                 "/ktl/KRuntimeModule.Test.cpp.o", "/logicallog/LogicalLogReadTask.cpp.o"))):
            forbidden += ("/ktl.h",)
        if target in KTL_LIBRARY_TARGETS or target in ("objects_KtlLoggerShimUnify", "objects_KtlLoggerInit"):
            if "-fdelayed-template-parsing" in command:
                errors.append(f"{obj}: KTL and logger libraries must parse templates eagerly")
        if (target in KTL_RUNTIME_TARGETS or target in ("objects_KtlLoggerShimUnify", "KtlLoggerShimUnifyTest")
                or target in ("objects_KtlLoggerInit", "KtlLoggerInitTest")
                or "/ktl/src/tools/" in obj):
            if any(flag in command for flag in ("-DCLANG_5_0_1_PLUS", "-DPLATFORM_UNIX", "-D__LINUX__")):
                errors.append(f"{obj}: KTL, its tests and Unify must build without legacy compiler and SF platform defines")
        if ("/sdk-imports" in command) != (target in PROVIDER_HEADERS):
            errors.append(f"{obj}: SDK overlay must be private to IDL providers")
        if any(arg.rstrip("/").endswith(("/prebuilt/sdk", "/prebuilt/internal")) for arg in shlex.split(command)):
            errors.append(f"{obj}: raw MIDL include directory in native compiler command")
        if target == "objects_TestHooks":
            forbidden += ("/TestHooks/TestHooks.h",)
        if target == "opensf_win32types_module":
            forbidden += ("/internal/pal_common.h", "/internal/pal.h", "/internal/palrt.h")
        if ".modmap" in command:
            scanned += 1
            errors.extend(check_map(build, obj, tracked_imports, target, module_files))
        if obj in tracked_imports["opensf.common.components"]:
            forbidden += ("/Common/ComponentConfig.h", "/Common/StateMachine.h", "/Common/Serializable.h",
                          "/Common/ComUnknownBase.h", "/Common/TraceEventWriter.h")
        else:
            forbidden += ("/Common/ComponentImports.h",)
        if obj not in tracked_imports["opensf.common.serialization"]:
            forbidden += ("/Common/FabricSerialization.h", "/Common/FabricSerializer.h")
        if not obj.endswith(("/common/serialization.cppm.o", "/FabricSerializer.cpp.o",
                             "/FabricSerializationHelper.test.cpp.o", "/serialization/HeaderFields.cpp.o")):
            forbidden += ("/Common/FabricSerializationHelper.h", "/Common/FabricSerializerImpl.h")
        source = Path(entry["directory"]) / entry["file"]
        forbidden += RAW_IDL_HEADERS if target in PROVIDER_HEADERS else MIDL_HEADERS
        if source.suffix == ".cpp" and TYPE_INCLUDE.search(source.read_text(encoding="utf-8-sig", errors="replace")):
            errors.append(f"{obj}: import opensf.fabrictypes or opensf.fabrictypes.internal directly")
        if target in IDL_PROVIDERS:
            forbidden += ("/ktl.h", "/KComAdapter.h", "/Common/ComPointer.h")
        if target == "opensf_common_com_module":
            forbidden += ("/ktl.h", "/compat/sdk/windows.h")
        if obj in tracked_imports["opensf.common.com"]:
            forbidden += ("/Common/ComPointer.h", "/Common/ComUnknownBase.h", "/Common/ComUnknownBaseDeclaration.h",
                          "/Common/ComUtility.h", "/Common/ComCompletedAsyncOperationContext.h",
                          "/Common/ComAsyncOperationContext.h", "/Common/ComProxyAsyncOperation.h",
                          "/Common/ComComponentRoot.h", "/Common/ComStringResult.h")
        if target in ("objects_ApiWrappers", "SfApiModules"):
            forbidden += ("/FabricServiceCommunication_.h", "/FabricTransport_.h")
        if obj in tracked_imports["opensf.api.agents"]:
            forbidden += ("/compat/sdk/rpc.h", "/compat/sdk/windows.h", "/FabricCommon.h",
                          "/FabricContainerActivatorService_.h", "/FabricFaultAnalysisService_.h",
                          "/FabricGatewayResourceManager_.h", "/FabricInfrastructureService_.h",
                          "/FabricTokenValidationService_.h", "/FabricUpgradeOrchestrationService_.h")
        if target == "objects_ApiWrappers" and obj in tracked_imports["opensf.fabricclient"] and source.suffix == ".cpp":
            forbidden += ("/compat/sdk/rpc.h", "/compat/sdk/windows.h", "/compat/sdk/sal.h",
                          "/FabricClient.h", "/FabricClient_.h")
        if obj in tracked_imports["opensf.api.store"] or obj in tracked_imports["opensf.api.transactions"]:
            forbidden += ("/compat/sdk/rpc.h", "/compat/sdk/windows.h", "/compat/sdk/sal.h",
                          "/FabricCommon.h", "/FabricRuntime.h", "/FabricRuntime_.h")
        if source.as_posix().endswith(("/api/store.cppm", "/api/transactions.cppm")):
            forbidden += ("/ktl.h", "/FabricClient.h", "/FabricClient_.h")
            if source.name == "transactions.cppm":
                forbidden += ("/FabricRuntime_.h",)
        if target in ("objects_FailoverRA", "RA.Test"):
            forbidden += ("/Common/ProcessUtility.h", "/Common/ProcessWait.h")
        if target == "objects_FailoverRA":
            if source.as_posix().endswith("/failover/ra/contracts.cppm"):
                forbidden += ("/ktl.h", "/Failover/ra/ProxyTypes.h")
            else:
                forbidden += ("/compat/sdk/rpc.h", "/compat/sdk/windows.h", "/FabricCommon.h",
                              "/FabricRuntime.h", "/FabricRuntime_.h")
            forbidden += ("/Common/ComProxyAsyncOperation.h",)
        if (target in ("objects_ImageStore", "ImageStore.Test", "objects_FileStoreService", "objects_Client")
                or source.as_posix().endswith(("/node/services.cppm", "/ClusterBaselineAsyncOperation.cpp"))):
            forbidden += ("/Common/SecurityDescriptor.h", "/Common/ProfileHandle.h")
            if not source.as_posix().endswith("/FileStoreService/Utility.cpp"):
                forbidden += ("/Common/Sid.h", "/compat/sdk/winnt.h")
            if not source.as_posix().endswith((
                    "/ImageStore/FileImageStore.cpp", "/ImageStore/ImageStoreAccessDescription.cpp",
                    "/ImageStore/ImageStoreFactory.cpp", "/FileStoreService/ImpersonatedSMBCopyContext.cpp",
                    "/FileStoreService/Utility.cpp")):
                forbidden += ("/Common/AccessToken.h",)
        if target == "objects_SystemServices":
            forbidden += ("/compat/sdk/windows.h",)
            if source.name != "ServiceDirectMessagingAgentMessage.cpp":
                forbidden += ("/Common/ErrorCodeDetails.h", "/systemservices/DirectMessagingFailureBody.h")
        if target == "objects_EntreeService" or (target == "Naming.Test" and source.name in (
                "Caching.test.cpp", "ServiceNotificationManager.test.cpp")):
            forbidden += ("/compat/sdk/rpc.h", "/FabricClient.h", "/FabricClient_.h")
        if obj.endswith(DATAGRAM_INTERFACE_OBJECTS):
            forbidden += ("/Transport/TransportSecurity.h", "/ServiceModel/transport/SecuritySettings.h")
        if obj.endswith(LINUX_CERTIFICATE_OBJECTS):
            forbidden += ("/Common/CryptoUtility.h",)
        native_replication_source = native_replication(target, source.as_posix())
        if target in ("objects_replication", "Replication.Test") or native_replication_source:
            forbidden += ("/compat/sdk/rpc.h", "/compat/sdk/windows.h", "/FabricCommon.h",
                          "/FabricRuntime.h", "/FabricRuntime_.h", "/Replication/ComReplicator.h",
                          "/Replication/ComOperation.h", "/Replication/ComOperationStream.h")
        if native_replication_source:
            forbidden += ("/Replication/RuntimeTypes.h", "/Replication/OperationTypes.h",
                          "/Common/ComPointer.h", "/Common/ComUnknownBase.h")
        if target == "SfReplicationModules":
            forbidden += ("/ktl.h", "/Replication/RuntimeTypes.h", "/Replication/ReplicatorTypes.h")
            if source.name != "contracts.cppm":
                forbidden += ("/FabricRuntime_.h", "/Replication/ComReplicator.h")
        if target == "SfStoreRuntime":
            forbidden += ("/FabricRuntime_.h", "/Store/ReplicatedStoreTypes.h", "/Store/TSSettingsTypes.h")
        native_replica = target in NATIVE_REPLICA_TARGETS and source.name not in (
            "RepairManagerServiceFactory.cpp", "CentralSecretServiceFactory.cpp")
        store_settings = source.name in (
            "TSReplicatedStoreSettings.cpp", "KeyValueStoreReplicaFactory.cpp", "NativeSettings.Test.cpp")
        if native_replica or store_settings or target == "objects_KtlLoggerNode" or source.name in (
                "StoreFactory.cpp", "FauxStore.cpp"):
            forbidden += ("/compat/sdk/rpc.h", "/FabricRuntime.h", "/FabricRuntime_.h",
                          "/Common/ComPointer.h", "/api/wrappers/ComSharedLogSettingsResult.h")
        if store_settings:
            forbidden += ("/ktllogger/SharedLogSettingsTypes.h",)
        if target == "objects_FileStoreService" and source.name != "FileStoreServiceFactory.cpp":
            forbidden += ("/FabricRuntime.h", "/FabricRuntime_.h", "/Store/KeyValueReplicaTypes.h",
                          "/FileStoreService/FileReplicaTypes.h", "/FileStoreService/FileStoreServiceFactory.h")
        if target in ("objects_FileStoreService", "objects_ImageStore") and source.name in (
                "FileStoreClient.cpp", "InternalFileStoreClient.cpp", "ImpersonatedSMBCopyContext.cpp",
                "PartitionContext.cpp", "Utility.cpp", "NativeImageStore.cpp", "ImageStoreFactory.cpp"):
            forbidden += ("/Store/StoreInterfaceTypes.h", "/Store/StoreTransactionTemplate.h")
        if obj.endswith("/servicemodel/manifest.cppm.o"):
            forbidden += ("/Common/CryptoUtility.h", "/Common/CryptoUtility.Linux.h")
        if source.name in ("ClientConnectionManager.cpp", "EntreeServiceProxy.cpp", "FileTransferGateway.cpp"):
            forbidden += ("/Transport/TransportSecurity.h",)
        if source.name in ("JobQueue.Test.cpp", "AsyncWorkJobQueue.Test.cpp", "JobQueueConfigSettingsHolder.cpp",
                           "ComProxyFabricTransportMessageHandler.cpp"):
            forbidden += ("/Common/ProcessUtility.h", "/Common/Environment.h")
        if source.name == "DesktopHandle.cpp" or source.as_posix().endswith(
                ("/servicemodel/events.cppm", "/testability/TestabilitySubsystem.Test.cpp")):
            forbidden += ("/compat/sdk/windows.h",)
        if target != "opensf_win32_records_module":
            forbidden += ("/compat/sdk/SocketRecords.h", "/compat/sdk/FileRecords.h")
        if target != "opensf_data_runtime_module":
            forbidden += ("/ReliableCollectionRuntime/dll/ReliableCollectionRuntime.h",
                          "/ReliableCollectionRuntime/dll/ReliableCollectionRuntime.Internal.h")
        if source.as_posix().endswith(("/Common/Endpoint.cpp", "/Common/Endpoint.Test.cpp", "/Common/IpUtility.cpp",
                                       "/Common/Sid.Linux.cpp", "/Common/AccessToken.cpp", "/Common/SecurityUtility.cpp",
                                       "/Common/SecurityPrincipalHelper.Linux.cpp", "/Common/ProcessWait.Test.cpp",
                                       "/Common/CryptoUtility.cpp", "/ImageStore/IImageStore.cpp", "/ImageStore/FileImageStore.Test.cpp",
                                       "/Common/RegistryKeyLinux.cpp",
                                       "/Common/Throw.cpp", "/retail/native/FabricGateway/Main.cpp",
                                       "/Common/ProcessUtility.cpp", "/DnsService/src/Utility.cpp")):
            forbidden += ("/compat/sdk/windows.h", "/compat/sdk/sal.h")
        if target == "Lease.Test":
            forbidden += ("/Common/Endpoint.h",)
        if source.as_posix().endswith("/common/json.cppm"):
            forbidden += ("/ktl.h", "/ktl/src/inc/kstatus.h")
        else:
            forbidden += ("/Common/JsonReaderHelper.h", "/Common/JsonReaderWriter.h", "/Common/EnumJsonSerializer.h")
            if source.name != "JsonBackend.cpp":
                forbidden += ("/Common/JsonBackend.h",)
        if not source.as_posix().endswith(("/Common/JsonBackend.cpp", "/Common/JsonSerialization.Test.cpp")):
            forbidden += ("/Common/JsonReader.h", "/Common/JsonWriter.h")
        if target != "opensf_common_json_interfaces_module":
            forbidden += ("/Common/JsonInterface.h",)
        if source.as_posix().endswith(("/common/json.cppm", "/common/json/interfaces.cppm")):
            forbidden += ("/Common/ComPointer.h", "/Common/ComUnknownBase.h")
        forbidden += ("/Common/File.Linux.h",)
        if not source.as_posix().endswith(XML_IMPLEMENTATIONS):
            forbidden += ("/Common/XmlReader.h", "/Common/XmlWriter.h")
        if target != "opensf_common_xml_interfaces_module":
            forbidden += ("/xmllite.h",)
        if target != "opensf_win32_certificates_module":
            forbidden += ("/wincrypt.h",)
        storage_source = "/src/prod/src/data/" in source.as_posix()
        if target in STORAGE_ADAPTERS and (source.suffix != ".cpp" or source.stem not in STORAGE_ADAPTERS[target]):
            errors.append(f"{obj}: unexpected storage adapter; compile native sources without SDK headers")
        if storage_source and target not in SDK_HEADER_FREE_TARGETS and target not in STORAGE_ADAPTERS and target not in (
                "objects_data_testcommon", "objects_txnreplicator_testcommon", "tstore.test", "txnreplicator.test"):
            errors.append(f"{obj}: unclassified storage target")
        if storage_source and target in SDK_HEADER_FREE_TARGETS:
            forbidden += ("/data/utilities/ComOperationTypes.h", "/txnreplicator/ReplicatorTypes.h",
                          "/txnreplicator/common/TransactionTypes.h", "/txnreplicator/common/ReplicationTypes.h",
                          "/loggingreplicator/LoggingReplicator.Internal.h",
                          "/loggingreplicator/LogManagerTypes.h", "/RuntimeApiTypes.h", "/FabricAsyncContextBase.h",
                          "/KComAdapter.h", "/Common/ComPointer.h", "/FabricRuntime.h", "/FabricRuntime_.h",
                          "/SfStatus.h")
            if source.name != "ITransactionalReplicatorFactory.cpp":
                forbidden += ("/txnreplicator/FactoryTypes.h",)
            if target != "objects_txnreplicator_settings":
                forbidden += ("/txnreplicator/common/SettingsTypes.h",)
        if storage_source and (target in SDK_HEADER_FREE_TARGETS or target == "objects_txnreplicator_common"):
            if source.name != "ComProxyOperationData.cpp":
                forbidden += ("/data/utilities/OperationTypes.h",)
        if target == "objects_data_utilities" and source.name in ("ComOperationData.cpp", "Partition.cpp"):
            forbidden += ("/FabricRuntime_.h", "/KComAdapter.h")
        if target in ("objects_ReliableCollectionRuntimeImpl", "tstore.test"):
            forbidden += ("/txnreplicator/FactoryTypes.h", "/testcommon/ComTestPartitionTypes.h")
            if source.name not in ("ComStateProviderFactory.cpp", "ConfigurationPackageChangeHandler.cpp",
                                    "TransactionalReplicatorCExports.cpp", "BufferOperations.Test.cpp"):
                forbidden += ("/ComRuntimeTypes.h", "/FabricRuntime.h", "/FabricRuntime_.h", "/KComAdapter.h",
                              "/Common/ComPointer.h", "/compat/sdk/rpc.h", "/compat/sdk/windows.h")
        if target == "objects_ReliableCollectionRuntimeImpl" and source.name in (
                "ReliableCollectionRuntimeImpl.cpp", "ReliableCollectionRuntimeMock.cpp"):
            forbidden += ("/ktl.h", "/ReliableCollectionRuntimeImpl/RuntimeTypes.h")
        if target == "objects_LogicalLog":
            forbidden += ("/ktllogger/SharedLogSettingsTypes.h", "/data/utilities/FileTypes.h")
        if target in LOGGING_CORE_TARGETS:
            forbidden += ("/loggingreplicator/EventSource.h", "/loggingreplicator/TracingHeaders.h")
        if target in LOGGING_CORE_TARGETS or (target == "objects_LoggingReplicatorRecovery" and source.name in (
                "EventSource.cpp", "FlushedRecordInfo.cpp", "PhysicalLogWriterCallbackManager.cpp")):
            forbidden += ("/loggingreplicator/LogManagerTypes.h", "/loggingreplicator/RecoveryTypes.h",
                          "/loggingreplicator/LoggingReplicator.Internal.h", "/KComAdapter.h",
                          "/txnreplicator/common/ReplicationTypes.h", "/FabricRuntime_.h")
        if target in STATE_MANAGER_CORE_TARGETS:
            forbidden += ("/statemanager/ManagerTypes.h", "/statemanager/StateManagerEventSource.h",
                          "/statemanager/StateManager.Public.h", "/statemanager/StateManager.Internal.h",
                          "/data/utilities/LockTypes.h")
        if target == "objects_statemanager_dispatch":
            forbidden += ("/statemanager/ManagerTypes.h",)
        if target in TRANSACTION_CORE_TARGETS or target == "objects_txnreplicator_common":
            forbidden += ("/txnreplicator/common/ReplicationTypes.h", "/txnreplicator/common/TransactionTypes.h")
        if target in TRANSACTION_CORE_TARGETS:
            forbidden += ("/data/logicallog/LogTypes.h", "/txnreplicator/common/OperationDataStreamContext.h",
                          "/txnreplicator/common/SettingsTypes.h", "/txnreplicator/common/MonitoringTypes.h")
        if target in TRANSACTION_CORE_TARGETS or target in (
                "objects_data_utilities_native", "objects_data_utilities_formatting", "objects_txnreplicator_common"):
            forbidden += ("/data/utilities/ComOperationTypes.h", "/KComAdapter.h", "/SfStatus.h")
            if target != "objects_txnreplicator_common":
                forbidden += ("/Common/ComPointer.h", "/FabricRuntime.h", "/FabricRuntime_.h")
        if target == "objects_Common" and source.name in (
                "Endpoint.cpp", "IpAddressPrefix.cpp", "IpUtility.cpp", "Socket.cpp"):
            forbidden += ("/ktl.h",)
        if target in ("objects_DnsService", "FabricDnsService", "objects_ServiceGroup", "ServiceGroup.Test"):
            forbidden += ("/compat/sdk/rpc.h", "/compat/sdk/windows.h", "/FabricCommon.h", "/FabricCommon_.h",
                          "/FabricRuntime.h", "/FabricRuntime_.h", "/FabricClient.h", "/FabricClient_.h")
        if target in ("objects_ServiceGroup", "ServiceGroup.Test") and obj not in tracked_imports["opensf.fabricruntime.internal"]:
            forbidden += ("/ServiceGroup/Service/ServiceGroup.Public.h",)
        if target == "objects_DnsService" and source.parent.name in ("DnsParser", "Transport"):
            forbidden += ("/compat/sdk/sal.h",)
        if source.as_posix().endswith(NATIVE_VALUES):
            native_values.add(obj)
            forbidden += ("/Common/NtStatusInterop.h", "/Common/FabricSerialization.h",
                          "/Common/FabricSerializationHelper.h")
            if source.name == "NativeValues.Test.cpp":
                forbidden += ("/Common/Win32Types.h",)
            for name, consumers in tracked_imports.items():
                if obj in consumers:
                    errors.append(f"{obj}: native value imports {name}; use a boundary adapter")
        if not args.snapshot_pal_headers and str(PAL_ROOT) + "/" in command:
            errors.append(f"{obj}: PAL source or include directory in native compiler command")
        if target in TYPE_PROVIDERS:
            forbidden += ("/Unknwn.h",)
        if target not in TYPE_PROVIDERS:
            for name, wrappers in SDK_IMPORTS.items():
                if obj not in tracked_imports[name]:
                    forbidden += wrappers
        objects[obj] = (target, source.as_posix(), forbidden, "compat/sdk" in command)

    for missing in sorted(REQUIRED_TARGETS - seen):
        errors.append(f"{missing}: no native C++ compile commands")
    pal_counts = Counter()
    errors.extend(check_dependencies(build, objects, pal_counts, native_values,
                                     tracked_imports["opensf.common.serialization"], args.snapshot_pal_headers))
    if errors:
        print(*errors, sep="\n", file=sys.stderr)
        return 1
    if args.snapshot_pal_headers:
        for target, count in sorted(pal_counts.items()):
            print(target, count)
        return 0
    print(f"Checked {len(objects)} native objects for PCHs, umbrella and generated SDK headers, "
          f"and {scanned} module maps.")
    for name, consumers in tracked_imports.items():
        print(f"{len(consumers)} objects import {name}.")
    print(f"{sum(pal_counts.values())} objects in {len(pal_counts)} targets include PAL headers.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
