set( LINUX_SOURCES
  ../ComApplicationHealthResult.cpp
  ../ComApplicationUpgradeProgressResult.cpp
  ../ComClientSettingsResult.cpp
  ../ComClusterHealthResult.cpp
  ../ComDataLossHandler.cpp
  ../ComComposeDeploymentUpgradeProgressResult.cpp
  ../ComDeployedApplicationHealthResult.cpp
  ../ComDeployedServicePackageHealthResult.cpp
  ../ComEnumeratePropertiesResult.cpp
  ../ComEseLocalStoreSettingsResult.cpp
  ../ComFabricChaosEventsSegmentResult.cpp
  ../ComFabricChaosReportResult.cpp
  ../ComFabricClient.cpp
  ../ComFabricClientConnection.cpp
  ../ComFabricClientFASResource.cpp
  ../ComFabricInvokeDataLossProgressResult.cpp
  ../ComFabricInvokeQuorumLossProgressResult.cpp
  ../ComFabricMovePrimaryResult.cpp
  ../ComFabricMoveSecondaryResult.cpp
  ../ComFabricNodeTransitionProgressResult.cpp
  ../ComFabricOrchestrationUpgradeStatusResult.cpp
  ../ComFabricRestartDeployedCodePackageResult.cpp
  ../ComFabricRestartNodeResult.cpp
  ../ComFabricRestartPartitionProgressResult.cpp
  ../ComFabricSendRequestAsyncOperation.cpp
  ../ComFabricServiceCommunicationListener.cpp
  ../ComFabricServiceCommunicationListenerFactory.cpp
  ../ComFabricStartNodeResult.cpp
  ../ComFabricStopNodeResult.cpp
  ../ComFabricUpgradeProgressResult.cpp
  ../ComFabricUpgradeOrchestrationServiceStateResult.cpp
  ../ComFaultAnalysisServiceAgent.cpp
  ../ComFaultAnalysisServiceAgentFactory.cpp
  ../ComGatewayInformationResult.cpp
  ../ComGetAclResult.cpp
  ../ComGetApplicationListResult.cpp
  ../ComGetApplicationLoadInformationResult.cpp
  ../ComGetApplicationNameResult.cpp
  ../ComGetApplicationNetworkListResult.cpp
  ../ComGetApplicationTypeListResult.cpp
  ../ComGetApplicationTypePagedListResult.cpp
  ../ComGetClusterHealthChunkResult.cpp
  ../ComGetClusterLoadInformationResult.cpp
  ../ComGetDeployedApplicationListResult.cpp
  ../ComGetDeployedApplicationPagedListResult.cpp
  ../ComGetDeployedCodePackageListResult.cpp
  ../ComGetDeployedNetworkCodePackageListResult.cpp
  ../ComGetDeployedNetworkListResult.cpp
  ../ComGetDeployedReplicaListResult.cpp
  ../ComGetDeployedServiceManifestListResult.cpp
  ../ComGetDeployedServiceReplicaDetailResult.cpp
  ../ComGetDeployedServiceTypeListResult.cpp
  ../ComGetComposeDeploymentStatusListResult.cpp
  ../ComGetNetworkListResult.cpp
  ../ComGetNetworkApplicationListResult.cpp
  ../ComGetNetworkNodeListResult.cpp
  ../ComGetNodeListResult.cpp
  ../ComGetNodeLoadInformationResult.cpp
  ../ComGetPartitionListResult.cpp
  ../ComGetPartitionLoadInformationResult.cpp
  ../ComGetProvisionedFabricCodeVersionListResult.cpp
  ../ComGetProvisionedFabricConfigVersionListResult.cpp
  ../ComGetRepairListResult.cpp
  ../ComGetReplicaListResult.cpp
  ../ComGetReplicaLoadInformationResult.cpp
  ../ComGetReplicatorStatusResult.cpp
  ../ComGetRollingUpgradeMonitoringPolicyResult.cpp
  ../ComGetServiceGroupMemberListResult.cpp
  ../ComGetServiceGroupMemberTypeListResult.cpp
  ../ComGetServiceListResult.cpp
  ../ComGetServiceNameResult.cpp
  ../ComGetServiceTypeListResult.cpp
  ../ComGetTestCommandStatusResult.cpp
  ../ComGetUnplacedReplicaInformationResult.cpp
  ../ComInfrastructureServiceAgent.cpp
  ../ComInfrastructureServiceAgentFactory.cpp
  ../ComKeyValueStoreEnumerator.cpp
  ../ComKeyValueStoreItemEnumerator.cpp
  ../ComKeyValueStoreItemMetadataEnumerator.cpp
  ../ComKeyValueStoreItemMetadataResult.cpp
  ../ComKeyValueStoreItemResult.cpp
  ../ComKeyValueStoreNotification.cpp
  ../ComKeyValueStoreNotificationEnumerator.cpp
  ../ComKeyValueStoreReplica.cpp
  ../ComKeyValueStoreReplicaFactory.cpp
  ../ComKeyValueStoreReplicaSettingsResult.cpp
  ../ComKeyValueStoreReplicaSettings_V2Result.cpp
  ../ComSharedLogSettingsResult.cpp
  ../ComNameEnumerationResult.cpp
  ../ComNamedProperty.cpp
  ../ComNamedPropertyMetadata.cpp
  ../ComNativeImageStoreClient.cpp
  ../ComNodeHealthResult.cpp
  ../ComPartitionHealthResult.cpp
  ../ComPropertyBatchResult.cpp
  ../ComProxyClientConnectionEventHandler.cpp
  ../ComProxyFaultAnalysisService.cpp
  ../ComProxyInfrastructureService.cpp
  ../ComProxyNativeImageStoreProgressEventHandler.cpp
  ../ComProxySecondaryEventHandler.cpp
  ../ComProxyServiceCommunicationMessageHandler.cpp
  ../ComProxyServiceConnectionEventHandler.cpp
  ../ComProxyServiceConnectionHandler.cpp
  ../ComProxyServiceNotificationEventHandler.cpp
  ../ComProxyStatelessServiceFactory.cpp
  ../ComProxyStoreEventHandler.cpp
  ../ComProxyStorePostBackupHandler.cpp
  ../ComProxyTokenValidationService.cpp
  ../ComProxyContainerActivatorService.cpp
  ../ComProxyTransaction.cpp
  ../ComProxyTransactionBase.cpp
  ../ComQueryResult.cpp
  ../ComReplicaHealthResult.cpp
  ../ComResolvedServicePartitionResult.cpp
  ../ComServiceDescriptionResult.cpp
  ../ComServiceEndpointsVersion.cpp
  ../ComServiceGroupDescriptionResult.cpp
  ../ComServiceHealthResult.cpp
  ../ComServiceNotification.cpp
  ../ComStateProvider.cpp
  ../ComStatefulServiceFactory.cpp
  ../ComStatefulServiceReplica.cpp
  ../ComStatefulServiceReplicaStatusResult.cpp
  ../ComStatefulServiceReplicaStatusResult.cpp
  ../ComStatelessServiceFactory.cpp
  ../ComStatelessServiceInstance.cpp
  ../ComStoreEventHandler.cpp
  ../ComStoreItemEnumerator.cpp
  ../ComStoreItemMetadataEnumerator.cpp
  ../ComStringMapResult.cpp
  ../ComTokenValidationServiceAgent.cpp
  ../ComContainerActivatorServiceAgent.cpp
  ../ComTokenValidationServiceAgentFactory.cpp
  ../ComTransaction.cpp
  ../ComTransactionBase.cpp
  ../Constants.cpp
  ../LocationChangeCallbackAdapter.cpp
  ../comfabricservicecommunicationclient.cpp
  ../comfabricservicecommunicationclientfactory.cpp
  ../comfabricservicecommunicationmessage.cpp
  ../ComFabricTransportSendRequestAsyncOperation.cpp
  ../ComFabricTransportOpenAsyncOperation.cpp
  ../ComFabricTransportCloseAsyncOperation.cpp
  ../ComFabricTransportMessage.cpp
  ../ComFabricTransportClient.cpp
  ../ComProxyFabricTransportMessageHandler.cpp
  ../ComFabricTransportListener.cpp
  ../ComFabricTransportListenerFactory.cpp
  ../ComProxyFabricTransportCallbackMessageHandler.cpp
  ../ComFabricTransportClientFactory.cpp
  ../ComProxyFabricTransportConnectionHandler.cpp
  ../ComProxyFabricTransportClientEventHandler.cpp
  ../ComFabricTransportClientConnection.cpp
  ../ComFabricChaosDescriptionResult.cpp
  ../ComFabricChaosScheduleDescriptionResult.cpp
  ../ComGatewayResourceManagerAgent.cpp
  ../ComGatewayResourceManagerAgentFactory.cpp
  ../ComProxyGatewayResourceManager.cpp
)

include_directories("..")

add_library(objects_ApiWrappers OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    add_library(SfApiModules OBJECT)
    set_property(TARGET objects_ApiWrappers SfApiModules PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(SfApiModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/api/transactions.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/api/communication.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/api/proxies.cppm")
    set_property(TARGET SfApiModules PROPERTY OPENSF_EAGER_TEMPLATES ON)
    target_link_libraries(SfApiModules PRIVATE SfComponentModules)
    set(api_contracts SfApiModules opensf::fabricruntime_internal_module opensf::fabriccommon_internal_module
        opensf::fabricclient_internal_module opensf::fabricimagestore_internal_module
        opensf::fabriccontaineractivatorservice_internal_module opensf::fabricfaultanalysisservice_internal_module
        opensf::fabricgatewayresourcemanager_internal_module opensf::fabricinfrastructureservice_internal_module
        opensf::fabrictokenvalidationservice_internal_module opensf::fabricupgradeorchestrationservice_internal_module)
    target_link_libraries(objects_ApiWrappers PRIVATE ${api_contracts})
    set(eager_modules
        "${CMAKE_SOURCE_DIR}/opensf/modules/api/agents.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/api/conversion.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/api/store.cppm")
    target_sources(objects_ApiWrappers PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules" FILES ${eager_modules}
            "${CMAKE_SOURCE_DIR}/opensf/modules/api/client.cppm")
    set_source_files_properties(${eager_modules} ../ComFabricClient.cpp
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    set_property(TARGET objects_ApiWrappers PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_eager_sources(
        "${CMAKE_SOURCE_DIR}/opensf/modules/api/client.cppm"
        ../ComGetRepairListResult.cpp ../ComInfrastructureServiceAgent.cpp
        ../ComNativeImageStoreClient.cpp ../ComProxyClientConnectionEventHandler.cpp
        ../ComProxyFaultAnalysisService.cpp ../ComProxyStatelessServiceFactory.cpp
        ../ComProxyContainerActivatorService.cpp ../ComStatefulServiceFactory.cpp
        ../ComStatelessServiceFactory.cpp ../ComContainerActivatorServiceAgent.cpp
        ../LocationChangeCallbackAdapter.cpp ../comproxyupgradeorchestrationservice.cpp)
    set_source_files_properties(../ComFabricClientFASResource.cpp PROPERTIES CXX_SCAN_FOR_MODULES OFF)
    target_sources(objects_ApiWrappers PRIVATE
        ../ComUpgradeOrchestrationServiceAgentFactory.cpp
        ../comupgradeorchestrationserviceagent.cpp
        ../comproxyupgradeorchestrationservice.cpp)
else()
    add_precompiled_header(objects_ApiWrappers ../stdafx.h)
endif()
add_library(${lib_ApiWrappers} STATIC $<TARGET_OBJECTS:objects_ApiWrappers>)
if(BUILD_SF_NATIVE)
    target_link_libraries(${lib_ApiWrappers} PRIVATE ${api_contracts})
endif()

set_target_properties(${lib_ApiWrappers} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

