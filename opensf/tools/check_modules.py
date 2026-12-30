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


PAL_ROOT = Path(__file__).resolve().parents[2] / "src/prod/src/pal"
SDK_ABI = Path(__file__).resolve().parents[1] / "compat/sdk"
PREBUILT = Path(__file__).resolve().parents[2] / "src/prod/src/prebuilt"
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
MIDL_HEADERS = tuple("/" + header for header in PROVIDER_HEADERS.values())
RAW_IDL_HEADERS = tuple("/prebuilt/" + directory + "/" + header
                        for directory in ("sdk", "internal") for header in PROVIDER_HEADERS.values())
SDK_FREE_TARGETS = {"opensf_utf16", "OpenSF.Utf16.Test", "objects_ktlnative",
                    "objects_ktlcore", "objects_ktlfull", "objects_KtlLoggerUser", "objects_KtlLoggerInit",
                    "objects_KtlLoggerShimUDriver", "objects_KtlLoggerShimUnify",
                    "KtlLoggerShimUDriverTest", "KtlLoggerShimUnifyTest",
                    "objects_LogicalLogNative", "OpenSF.LogicalLog.Test",
                    "objects_data_utilities_native", "objects_txnreplicator_common_native",
                    "objects_statemanager_native", "objects_LoggingReplicatorNative",
                    "objects_ktlfile", "objects_ktllttng", "SfWideString",
                    "KTimerAwaitableTest", "KThreadingTest", "KVolumeNamespaceTest",
                    "KBlockFileTest", "KLogPathTest",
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
SDK_HEADER_FREE_CONSUMERS = {
    "objects_Common", "Common.Test", "SfFormatting",
    "objects_DnsService", "FabricDnsService", "OpenSF.DnsWire.Test", "OpenSF.DnsUdp.Test",
    "objects_ServiceGroup", "ServiceGroup.Test", "objects_store", "objects_kcomadapter",
    "objects_data_utilities", "objects_txnreplicator_common", "objects_LoggingReplicator",
    "objects_TransactionalReplicator", "objects_ReliableCollectionRuntimeImpl",
    "objects_data_testcommon", "objects_txnreplicator_testcommon", "txnreplicator.test", "tstore.test",
    "objects_Failover", "objects_FailoverCommon", "SfFailoverModules", "objects_FailoverFM", "FM.Test",
    "objects_FailoverRA", "SfRAModules", "RA.Test", "objects_replication", "SfReplicationModules", "Replication.Test",
    "objects_SystemServices", "objects_Communication", "objects_HealthManager", "objects_NetworkInventoryManager",
    "objects_ManagementSubsystem", "ClusterManager.SingleNode.Test", "OpenSF.ManagementSubsystem.Test",
    "objects_Testability", "Testability.Test", "FabricNode.TestHost", "FabricTypeHost",
    "objects_LoadBalancingCommon", "objects_LoadBalancing",
    "SfLoadBalancingModules", "LoadBalancing.Test",
    "objects_ApiWrappers", "SfApiModules", "OpenSF.ComTransaction.Test",
}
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
    "opensf_common_com_config_module", "opensf_common_xml_interfaces_module", "opensf_data_runtime_module",
    "opensf_win32_scalars_module", "opensf_win32_errors_module", "opensf_win32_records_module",
    "opensf_win32_security_module", "opensf_win32_certificates_module",
    "OpenSF.DnsWire.Test", "OpenSF.DnsUdp.Test", "SfFormatting",
    "objects_KmUnitUser",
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
    "/ServiceModel/PublicFabricTypes.h", "/ServiceModel/InternalFabricTypes.h",
    "/evntprov.h", "/perflib.h", "/winperf.h", "/compat/sdk/security.h", "/windef.h",
    "/compat/sdk/bldver.h", "/compat/sdk/Shlwapi.h", "/compat/sdk/synchapi.h",
    "/compat/sdk/winbase.h", "/compat/sdk/wincon.h", "/compat/sdk/winsvc.h",
    "/ktlevents.um.h", "/ktlpal.h", "/paldef.h", "/palundef.h", "/palhandle.h", "/KInterlocked.h",
    "/KtlRecords.h", "/kavltree.h", "/ksocket.h", "/dbghelp.h", "/winsock2.h", "/FileFlags.h",
    "/strsafe.h", "/intsafe.h", "/IntrusiveLinks.h", "/IoBuffers.Windows.h", "/compat/sdk/SdkMacros.h",
    "/compat/sdk/Overlapped.h", "/compat/sdk/GuidComparison.h", "/compat/sdk/ntstatus.h",
    "/compat/sdk/ntdef.h", "/Common/ntincludes.h",
    "/ktl/src/inc/knt.h", "/ktl/src/inc/ksemaphore.h", "/ktl/src/inc/kthread.h", "/ktl/src/inc/kspinlock.h",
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
    "opensf.replication.contracts": ("/Replication/ComReplicatorTypes.h",),
    "opensf.replication.operations": ("/Replication/OperationTypes.h",),
    "opensf.replication.proxies": ("/Replication/RuntimeTypes.h",),
    "opensf.win32.scalars": (),
    "opensf.win32.errors": (),
    "opensf.win32.records": ("/Common/File.Linux.h", "/Common/DesktopHandle.h", "/Common/WorkstationHandle.h"),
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
FILE_STORE_RECORD_ADAPTERS = {"FileAsyncOperation.cpp", "ImpersonatedSMBCopyContext.cpp", "Utility.cpp"}
SDK_HEADER_FREE_OBJECTS = DATAGRAM_INTERFACE_OBJECTS + LINUX_CERTIFICATE_OBJECTS + (
    "/ComUnknownBase.cpp.o", "/ComUtility.cpp.o", "/ComPointer.Test.cpp.o", "/ComUnknownBase.Test.cpp.o",
    "/TestStateProvider.Test.cpp.o", "/ktl/MetadataSnapshots.Test.cpp.o", "/IOMonitor.Test.cpp.o",
    "/KtlLoggerConfig.cpp.o", "/store/NativeSettings.Test.cpp.o", "/FauxStore.cpp.o",
    "/filestore/NativeRecords.Test.cpp.o", "/NativeImageStore.cpp.o", "/ImageStoreFactory.cpp.o",
    "/objects_Common.dir/__/Trace.cpp.o", "/TextTraceWriter.cpp.o", "/TraceTextFileSink.cpp.o",
    "/Zip/Zip_Linux.cpp.o", "/StringResource.cpp.o", "/StringUtility.cpp.o", "/KtlSF.Common.cpp.o",
    "/KtlProxyAsyncOperation.cpp.o", "/KtlProxyAsyncOperation.Test.cpp.o", "/CertDirMonitor.Test.cpp.o",
    "/AsyncExclusiveLock.test.cpp.o", "/ExpiringSet.Test.cpp.o", "/IntrusiveList.Test.cpp.o",
    "/LruCache.test.cpp.o", "/LruCacheWaiterList.test.cpp.o", "/ReaderQueue.Test.cpp.o",
    "/Threadpool.Test.cpp.o", "/Timer.Test.cpp.o", "/FabricSerializationHelper.test.cpp.o",
    "/MockFabricClientImpl.cpp.o", "/TestClientFactory.cpp.o", "/CopyType.cpp.o",
    "/EseReplicatedStoreRepairPolicy.cpp.o", "/TSComponent.cpp.o", "/TSEnumerationBase.cpp.o",
    "/TSEnumeration.cpp.o", "/TSTransaction.cpp.o",
    "/SecurityPrincipalHelper.cpp.o", "/FabricClientImpl.cpp.o",
    "/ApplicationUpgradeProgressResult.cpp.o", "/UpgradeProgressResult.cpp.o",
    "/AzureImageStore.cpp.o", "/FileImageStore.cpp.o", "/ImageStoreAccessDescription.cpp.o",
    "/NativeImageStoreProgressState.cpp.o", "/ImageStoreUtility.cpp.o", "/ImageStoreUtility.Test.cpp.o",
    "/AccountHelper.cpp.o", "/AccountHelper.Test.cpp.o", "/SecurityConfig.Certificates.cpp.o",
    "/CentralSecretServiceConfig.cpp.o", "/servicemodel/manifest.cppm.o",
    "/FabricEnvironment.cpp.o", "/TraceEvent.cpp.o", "/TraceSession.cpp.o",
    "/WinFabLayoutSpecification.cpp.o", "/WinFabRunLayoutSpecification.cpp.o",
    "/StackTrace.Linux.cpp.o", "/StackTrace.Test.cpp.o", "/componentroot.cpp.o",
    "/ProcessHandle.cpp.o", "/JobHandle.cpp.o", "/TokenHandle.cpp.o", "/ImpersonationContext.cpp.o",
    "/ProcessWait.Linux.cpp.o", "/ImageBuilderProcesses.cpp.o", "/ImageBuilderProcesses.Linux.cpp.o",
    "/ImageBuilderProcesses.Linux.Test.cpp.o",
    "/ErrorCodeDetails.cpp.o",
    "/FileChangeMonitor.Linux.cpp.o", "/FileChangeMonitor.Test.cpp.o",
    "/CachedFile.cpp.o", "/CachedFile.Test.cpp.o", "/MonitoredConfigSettingsConfigStore.cpp.o",
    "/UnreliableTransportHelper.cpp.o", "/servicemodel/deployment.cppm.o",
    "/Socket.cpp.o", "/IpAddressPrefix.cpp.o", "/IpUtility.Test.cpp.o",
    "/gateway/FabricGateway.Test.cpp.o",
    "/Environment.cpp.o", "/Environment.Linux.cpp.o", "/Environment.Test.cpp.o",
    "/ContainerEnvironment.cpp.o", "/FileConfigStore.cpp.o", "/FileReaderWriterLock.Linux.cpp.o",
    "/EventLoop.cpp.o", "/MutexHandle.cpp.o", "/NamingUri.Test.cpp.o",
    "/RouterTestHelper.cpp.o", "/EseStoreTestHelper.cpp.o", "/servicemodel/hosting.cppm.o",
    "/FileWriter.cpp.o", "/CertDirMonitor.Linux.cpp.o", "/TraceManifestGenerator.cpp.o",
    "/File.test.cpp.o", "/FileLock.Test.cpp.o", "/LongPath.Test.cpp.o", "/TextTraceWriter.Test.cpp.o",
    "/FabricClientImpl.CreateContainerAppAsyncOperation.cpp.o", "/FileStreamFullCopyContext.cpp.o",
    "/FileSender.cpp.o", "/FileReceiver.cpp.o", "/FileTransferClient.cpp.o", "/FileTransferGateway.cpp.o",
    "/StorageFile.cpp.o",
    "/Path.Test.cpp.o", "/FileLock.Linux.cpp.o", "/CabOperations.cpp.o", "/Storage.LocalStoreAdapter.cpp.o",
    "/BuildLayoutSpecification.cpp.o", "/StoreLayoutSpecification.cpp.o", "/RunLayoutSpecification.cpp.o",
    "/FabricDeploymentSpecification.cpp.o", "/ImageModelUtility.cpp.o",
    "/servicemodel/configstores.cppm.o", "/servicemodel/upgrades.cppm.o",
    "/ProcessInfo.cpp.o", "/RwLock.cpp.o", "/ThreadErrorMessages.cpp.o", "/CodePackageIdentifier.cpp.o",
    "/JobQueueConfigSettingsHolder.cpp.o", "/JobQueue.Test.cpp.o", "/AsyncWorkJobQueue.Test.cpp.o",
    "/FabricClientImpl.ClientAsyncOperationBase.cpp.o", "/ServiceAddressTracker.cpp.o",
    "/LruClientCacheManager.cpp.o", "/IpcHealthReportingClient.cpp.o",
    "/servicemodel/naming.cppm.o", "/servicemodel/failover.cppm.o", "/servicemodel/queryresults.cppm.o",
    "/servicemodel/management.cppm.o", "/RepairTask.cpp.o", "/Serializer.Test.cpp.o",
    "/StateMachine.cpp.o", "/StateMachine.Test.cpp.o", "/AsyncOperationWorkJobItem.cpp.o",
    "/FabricNodeConfig.Test.cpp.o", "/LinkableAsyncOperation.Test.cpp.o",
    "/EntityStateFlags.cpp.o", "/HealthEventStoreData.cpp.o", "/ReportRequestContext.cpp.o",
    "/SequenceStreamRequestContext.cpp.o", "/SequenceStreamStoreData.cpp.o",
    "/ClusterAttributesStoreData.cpp.o", "/DeployedApplicationAttributesStoreData.cpp.o",
    "/DeployedServicePackageAttributesStoreData.cpp.o", "/NodeAttributesStoreData.cpp.o",
    "/PartitionAttributesStoreData.cpp.o", "/ReplicaAttributesStoreData.cpp.o", "/ServiceAttributesStoreData.cpp.o",
    "/ClearComposeDeploymentUpgradeContextAsyncOperation.cpp.o", "/ClearSingleInstanceDeploymentUpgradeContextAsyncOperation.cpp.o",
    "/ContainerGroupAppTypeNameVersionGenerator.cpp.o", "/DockerComposeAppTypeNameVersionGenerator.cpp.o",
    "/DeleteSingleInstanceDeploymentContextAsyncOperation.cpp.o", "/ReplaceSingleInstanceDeploymentContextAsyncOperation.cpp.o",
    "/InfrastructureTaskContext.cpp.o", "/MigrateDataAsyncOperation.cpp.o",
    "/ProcessApplicationTypeContextAsyncOperation.cpp.o", "/ServiceContext.cpp.o",
    "/ApiMonitoring.ApiNameDescription.cpp.o", "/AsyncFabricComponent.cpp.o",
    "/FabricComponent.cpp.o", "/FabricComponentState.cpp.o", "/threadpool/Work.cpp.o",
    "/repair/records.cppm.o", "/RepairImpactDescriptionBase.cpp.o",
    "/RepairResourceIdentifierBase.cpp.o", "/RepairTargetDescriptionBase.cpp.o",
    "/NodeRepairImpactDescription.cpp.o", "/NodeRepairTargetDescription.cpp.o",
    "/KeyValueStoreTransaction.cpp.o", "/KeyValueStoreEnumeratorBase.cpp.o",
    "/KeyValueStoreItemEnumerator.cpp.o", "/KeyValueStoreItemMetadataEnumerator.cpp.o",
    "/Guid.cpp.o", "/WaitHandle.cpp.o", "/TraceConsoleSink.cpp.o", "/NamingServiceCuidCollection.cpp.o",
    "/ManagementConfig.cpp.o", "/Bique.Test.cpp.o", "/IntrusivePtr.Test.cpp.o",
    "/ServiceLookupTable.cpp.o", "/CachedServiceTableEntry.cpp.o", "/MatchedServiceTableEntry.cpp.o",
    "/common/serialization.cppm.o", "/FabricSerializer.cpp.o", "/Uri.cpp.o",
    "/VersionRange.cpp.o", "/VersionRangeCollection.cpp.o", "/MigrationInitData.cpp.o",
    "/servicemodel/faultanalysis.cppm.o", "/servicemodel/chaos.cppm.o",
    "/servicemodel/health.cppm.o", "/servicemodel/query.cppm.o", "/servicemodel/modelv2.cppm.o",
    "/common/json.cppm.o", "/BackupRestoreData.cpp.o",
    "/NamingUri.cpp.o", "/Uri.Parser.cpp.o", "/naming/broadcast.cppm.o", "/naming/hierarchy.cppm.o",
    "/FabricCodeVersion.cpp.o", "/FabricConfigVersion.cpp.o", "/FabricVersion.cpp.o",
    "/FabricVersionInstance.cpp.o", "/CallSystemServiceResult.cpp.o",
    "/common/ErrorCodeModule.Test.cpp.o", "/serialization/AccessControl.Test.cpp.o",
    "/replication/diagnostics.cppm.o", "/replication/events.cppm.o", "/store/events.cppm.o",
    "/store/records.cppm.o", "/ReplicatedStoreEventSource.cpp.o", "/KeyValueStoreItemResult.cpp.o",
    "/KeyValueStoreItemMetadataResult.cpp.o", "/KeyValueStoreQueryResultWrapper.cpp.o",
    "/FullCopyMode.cpp.o", "/StoreBackupOption.cpp.o", "/QueryAddressGenerator.cpp.o",
    "/SecurityConfig.cpp.o", "/X509FindType.cpp.o", "/X509Identity.cpp.o", "/X509PubKey.cpp.o",
    "/ThumbprintSet.cpp.o", "/DnsValidateName.cpp.o",
    "/CommonConfig.cpp.o", "/ComponentConfig.cpp.o", "/Config.cpp.o", "/ConfigEntryBase.cpp.o",
    "/ConfigEntryUpgradePolicy.cpp.o", "/ConfigEventSource.cpp.o", "/ConfigStore.cpp.o",
    "/X509StoreLocation.cpp.o", "/ConfigSettingsConfigStore.cpp.o", "/ConfigOverrideDescription.cpp.o",
    "/ConfigParameter.cpp.o", "/ConfigSection.cpp.o", "/ConfigSettings.cpp.o",
    "/ConfigParameterOverride.cpp.o", "/ConfigSectionOverride.cpp.o", "/ConfigSettingsOverride.cpp.o",
    "/common/tracing.cppm.o", "/StructuredTrace.Linux.cpp.o", "/TraceEventContext.cpp.o",
    "/TraceKeywords.cpp.o", "/TraceSinkFilter.cpp.o",
    "/data/diagnostics.cppm.o", "/PerformanceCounterAverageTimerData.cpp.o",
    "/PerformanceCounterDefinition.cpp.o", "/PerformanceCounterSet.cpp.o",
    "/PerformanceCounterSetDefinition.cpp.o", "/PerformanceCounterSetInstance.cpp.o",
    "/PerformanceCounterSetInstanceType.cpp.o", "/PerformanceCounterType.cpp.o",
    "/PerformanceProvider.cpp.o", "/PerformanceProviderCollection.cpp.o",
    "/PerformanceProviderDefinition.cpp.o", "/PerformanceCounter.Test.cpp.o",
)
WINDOWS_ADAPTERS = (
    "/opensf/modules/win32/records.cppm", "/opensf/modules/data/paths.cppm",
    "/opensf/tests/common/CommonPrimitives.Test.cpp",
    "/opensf/modules/com.cppm", "/opensf/modules/imagemodel.cppm",
)
FILE_ADAPTERS = (
    "/Common/File.cpp", "/Common/Directory.cpp", "/Common/Directory.test.cpp",
    "/Common/ComXmlFileStream.cpp", "/Common/RealConsole.Linux.cpp",
)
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
    if target in IDL_PROVIDERS:
        name = IDL_PROVIDERS[target]
        provided = [item["logical-name"] for rule in scan["rules"] for item in rule.get("provides", [])]
        if provided != [name]:
            yield f"{obj}: expected IDL module {name}, found {provided}"
        if name not in INTERNAL_IDL and (internal or "opensf.fabrictypes.internal" in files):
            yield f"{obj}: public IDL depends on internal SDK declarations"
    if internal and target in ("OpenSF.Com.Test", "objects_kcomadapter", "SfStoreRuntime"):
        yield f"{obj}: public COM consumer depends on internal IDL: {sorted(internal)}"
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


def check_dependencies(build, objects, pal_counts, native_values, serialization_importers, snapshot):
    pal_prefixes = (str(PAL_ROOT) + "/", os.path.relpath(PAL_ROOT, build) + "/")
    abi_prefixes = (str(SDK_ABI) + "/", os.path.relpath(SDK_ABI, build) + "/")
    # Bound both Ninja's command line and the dependency listing held in memory.
    names = list(objects)
    for start in range(0, len(names), 64):
        batch = names[start:start + 64]
        output = subprocess.check_output(["ninja", "-t", "deps", *batch], cwd=build, text=True)
        pending = set(batch)
        for record in output.strip().split("\n\n"):
            header, *dependencies = record.splitlines()
            obj = header.split(": ", 1)[0]
            pending.discard(obj)
            if not header.endswith("(VALID)"):
                yield f"{obj}: missing or stale Ninja dependencies"
            target, source, forbidden = objects[obj]
            if obj in serialization_importers and (
                    "/Common/FabricSerialization.h" not in record or target in (
                        "objects_Common", "OpenSF.SerializationFields.Test") or obj.endswith((
                            "/Uri.Test.cpp.o", "/NamingUri.Test.cpp.o", "/VersionRangeCollection.test.cpp.o"))):
                forbidden += ("/ktl.h", "/linuxinc/kstatus.h")
            raw = [Path(path.strip()).name for path in dependencies if "/sdk-imports/midl-" in path]
            midl = PROVIDER_HEADERS.get(target)
            expected = ["midl-" + midl] if midl else []
            if raw != expected:
                yield f"{obj}: expected MIDL headers {expected}, found {raw}"
            if not midl and "/sdk-imports/" in record:
                yield f"{obj}: SDK overlay dependency outside an IDL provider"
            lease_api = (target == "objects_Lease"
                         or (target == "objects_LeaseAgent" and source.endswith((
                             "/DummyLeaseDriver.cpp", "/LeaseAgent.cpp", "/LeasePartner.cpp")))
                         or (target == "Lease.Test" and source.endswith((
                             "/LeaseLayerApi.Test.cpp", "/LeaseWire.Linux.Test.cpp"))))
            lease_api = lease_api and "/Lease/inc/public/leaselayerpublic.h" in record
            if not lease_api and target != "opensf_lease_types_module":
                forbidden += ("/Lease/inc/public/leaselayerinc.h", "/Lease/inc/public/leaselayerpublic.h")
            if "/compat/sdk/windows.h" in record and "/compat/sdk/rpc.h" not in record:
                if not lease_api and not source.endswith(WINDOWS_ADAPTERS):
                    yield f"{obj}: windows.h outside RPC, lease, COM and file/path adapters"
            if "/compat/sdk/sal.h" in record and "/compat/sdk/FabricAbi.h" not in record:
                yield f"{obj}: SAL annotations outside an SDK ABI boundary"
            if ("/compat/sdk/winnt.h" in record and target != "opensf_win32_security_module"
                    and "/Lease/linux/leaselayerio.h" not in record):
                yield f"{obj}: winnt.h outside the security provider and lease driver"
            if ("/compat/sdk/rpc.h" in record or "/compat/sdk/rpcndr.h" in record) and not (
                    midl or source.endswith("_i.c")):
                yield f"{obj}: RPC headers outside SDK providers and MIDL IID definitions"
            if ("/compat/sdk/wtypes.h" in record and target not in TYPE_PROVIDERS
                    and target != "opensf_win32_records_module"):
                yield f"{obj}: wtypes.h outside generated SDK types and record provider"
            uses_pal = False
            sdk_header_free = (obj in native_values or target in SDK_HEADER_FREE_TARGETS
                               or obj.endswith(SDK_HEADER_FREE_OBJECTS) or target in SDK_HEADER_FREE_CONSUMERS
                               or native_replication(target, source))
            if target in ("objects_LeaseAgent", "Lease.Test") and not lease_api:
                sdk_header_free = True
            if target == "objects_FileStoreService" and Path(source).name not in FILE_STORE_RECORD_ADAPTERS:
                sdk_header_free = not source.endswith("/FileStoreServiceFactory.cpp")
            transport_provider = obj.endswith(("/common/components.cppm.o", "/servicemodel/security.cppm.o"))
            for path in dependencies:
                if target == "SfComponentModules" and "/Hosting2/" in path:
                    yield f"{obj}: shared component interface depends on Hosting2: {path.strip()}"
                if transport_provider and "/Transport/" in path:
                    yield f"{obj}: shared interface depends on Transport: {path.strip()}"
                if path.endswith(forbidden):
                    yield f"{obj}: unexpected dependency on {path.strip()}"
                if sdk_header_free and path.lstrip().startswith(abi_prefixes):
                    yield f"{obj}: unexpected SDK ABI dependency on {path.strip()}"
                if not uses_pal and path.lstrip().startswith(pal_prefixes):
                    uses_pal = True
                    if not snapshot or obj in native_values:
                        yield f"{obj}: unexpected PAL dependency on {path.strip()}"
            if uses_pal:
                pal_counts[target] += 1
        for obj in sorted(pending):
            yield f"{obj}: missing Ninja dependency record"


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
        if ("/sdk-imports" in command) != (target in PROVIDER_HEADERS):
            errors.append(f"{obj}: SDK overlay must be private to IDL providers")
        if any(arg.rstrip("/").endswith(("/prebuilt/sdk", "/prebuilt/internal")) for arg in shlex.split(command)):
            errors.append(f"{obj}: raw MIDL include directory in native compiler command")
        if target in SDK_HEADER_FREE_TARGETS and "compat/sdk" in command:
            errors.append(f"{obj}: SDK include directory in native compiler command")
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
        if obj.endswith("/common/serialization.cppm.o"):
            forbidden += ("/kserial.h",)
        source = Path(entry["directory"]) / entry["file"]
        forbidden += RAW_IDL_HEADERS if target in PROVIDER_HEADERS else MIDL_HEADERS
        if source.suffix == ".cpp" and TYPE_INCLUDE.search(source.read_text(encoding="utf-8-sig", errors="replace")):
            errors.append(f"{obj}: import opensf.fabrictypes or opensf.fabrictypes.internal directly")
        if target in IDL_PROVIDERS:
            forbidden += ("/ktl.h", "/KComAdapter.h", "/Common/ComPointer.h")
        if target == "opensf_common_com_module":
            forbidden += ("/ktl.h", "/Common/InternalComContracts.h", "/compat/sdk/windows.h")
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
            forbidden += ("/ktllogger/SharedLogSettingsTypes.h", "/ktllogger/sys/inc/ktllogger.h")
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
                                       "/Common/ProcessUtility.Linux.cpp", "/DnsService/src/Utility.cpp")):
            forbidden += ("/compat/sdk/windows.h", "/compat/sdk/sal.h")
        if target == "Lease.Test":
            forbidden += ("/Common/Endpoint.h",)
        if source.as_posix().endswith("/common/json.cppm"):
            forbidden += ("/ktl.h", "/linuxinc/kstatus.h")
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
        if not source.as_posix().endswith(FILE_ADAPTERS):
            forbidden += ("/Common/File.Linux.h",)
        if not source.as_posix().endswith(XML_IMPLEMENTATIONS):
            forbidden += ("/Common/XmlReader.h", "/Common/XmlWriter.h")
        if target != "opensf_common_xml_interfaces_module":
            forbidden += ("/xmllite.h",)
        if target != "opensf_win32_certificates_module" and not source.as_posix().endswith("/servicemodel/security.cppm"):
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
        if "/kxm/user/" not in source.as_posix() and target != "KCompletionQueueTest":
            forbidden += ("/kxm/user/inc/KXMApi.h", "/kxm/common/KUShared.h")
            if source.name not in ("LinuxBlockFile.cpp", "kblockfile.cpp"):
                forbidden += ("/kxm/common/KxmRequest.h",)
        if target == "objects_KmUnitUser":
            forbidden += ("/compat/sdk/windows.h", "/compat/sdk/sal.h", "/compat/sdk/rpc.h", "/compat/sdk/winnt.h")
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
        objects[obj] = (target, source.as_posix(), forbidden)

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
