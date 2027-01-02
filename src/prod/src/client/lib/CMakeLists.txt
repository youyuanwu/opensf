set( LINUX_SOURCES
  ../ApplicationUpgradeProgressResult.cpp
  ../ChaosReportResult.cpp
  ../ChaosEventsSegmentResult.cpp
  ../CallSystemServiceResult.cpp
  ../ClientConfig.cpp
  ../ClientConnectionManager.cpp
  ../ClientHealthReporting.cpp
  ../ClientFactory.cpp
  ../constants.cpp
  ../FabricClientImpl.cpp
  ../FabricClientImpl.ClientAsyncOperationBase.cpp
  ../FabricClientImpl.CreateContainerAppAsyncOperation.cpp
  ../FabricClientImpl.LocationChangeNotificationAsyncOperation.cpp
  ../FabricClientImpl.RequestReplyAsyncOperation.cpp
  ../FabricClientImpl.ForwardToServiceAsyncOperation.cpp
  ../FabricClientImpl.DeleteServiceAsyncOperation.cpp
  ../FabricClientImpl.GetServiceDescriptionAsyncOperation.cpp
  ../FabricClientInternalSettings.cpp
  ../FabricClientInternalSettingsHolder.cpp
  ../FileReceiver.cpp
  ../FileSender.cpp
  ../FileTransferClient.cpp
  ../HealthReportClientState.cpp
  ../HealthReportingComponent.cpp
  ../IpcHealthReportingClient.cpp
  ../HealthReportingComponent.SequenceStream.cpp
  ../HealthReportSortedList.cpp
  ../HealthReportWrapper.cpp
  ../InvokeDataLossProgressResult.cpp
  ../InvokeQuorumLossProgressResult.cpp
  ../LruClientCacheEntry.cpp
  ../LruClientCacheManager.cpp
  ../LruClientCacheManager.CacheAsyncOperationBase.cpp
  ../LruClientCacheManager.GetPsdAsyncOperation.cpp
  ../LruClientCacheManager.ResolveServiceAsyncOperation.cpp
  ../LruClientCacheManager.UpdateCacheEntryAsyncOperation.cpp
  ../LruClientCacheManager.UpdateServiceTableEntryAsyncOperation.cpp
  ../LruClientCacheManager.ParallelUpdateCacheEntriesAsyncOperation.cpp
  ../LruClientCacheManager.PrefixResolveServiceAsyncOperation.cpp
  ../LruClientCacheManager.ProcessServiceNotificationAsyncOperation.cpp
  ../MovePrimaryResult.cpp
  ../MoveSecondaryResult.cpp
  ../NodeTransitionProgressResult.cpp
  ../OrchestrationUpgradeStatusResult.cpp
  ../UpgradeOrchestrationServiceStateResult.cpp
  ../PropertyBatchResult.cpp
  ../ResolvedServicePartitionCacheEntry.cpp
  ../ResolvedServicePartitionResult.cpp
  ../RestartDeployedCodePackageResult.cpp
  ../RestartNodeResult.cpp
  ../RestartPartitionProgressResult.cpp
  ../ServiceAddressTrackerManager.cpp
  ../ServiceAddressTracker.cpp
  ../ServiceAddressTrackerCallbacks.cpp
  ../ServiceAddressTrackerPollRequests.cpp
  ../ServiceNotificationClient.cpp
  ../ServiceNotificationResult.cpp
  ../StartNodeResult.cpp
  ../StopNodeResult.cpp
  ../UpgradeProgressResult.cpp
  ../Utility.cpp
  ../ChaosDescriptionResult.cpp
  ../ChaosScheduleDescriptionResult.cpp
)

include_directories("..")

add_library(objects_Client OBJECT ${LINUX_SOURCES})
add_library(${lib_Client} STATIC $<TARGET_OBJECTS:objects_Client>)

if(BUILD_SF_NATIVE)
    set_target_properties(objects_Client PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    target_sources(objects_Client PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/client/config.cppm")
    target_link_libraries(objects_Client PRIVATE ClientServerTransport opensf::os_module)
    target_link_libraries(${lib_Client} PUBLIC ClientServerTransport)
else()
    add_precompiled_header(objects_Client ../stdafx.h)
endif()

set_target_properties(${lib_Client} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

