set(LINUX_SOURCES
../AckSender.cpp
../ApiMonitoringWrapper.cpp
../DecayAverage.cpp
../BatchedHealthReporter.cpp
../ComFromBytesOperation.cpp
../ComOperation.cpp
../ComOperationDataAsyncEnumerator.cpp
../ComOperationStream.cpp
../ComOperationStream.GetOperationOperation.cpp
../ComProxyAsyncEnumOperation.cpp
../ComProxyStatefulServicePartition.cpp
../ComProxyStateProvider.cpp
../ComReplicator.BaseOperation.cpp
../ComReplicator.BuildIdleReplicaOperation.cpp
../ComReplicator.CatchupReplicaSetOperation.cpp
../ComReplicator.ChangeRoleOperation.cpp
../ComReplicator.CloseOperation.cpp
../ComReplicator.cpp
../ComReplicatorFactory.cpp
../ComReplicator.OnDatalossOperation.cpp
../ComReplicator.OpenOperation.cpp
../ComReplicator.ReplicateOperation.cpp
../ComReplicator.UpdateEpochOperation.cpp
../ComUserDataOperation.cpp
../Constants.cpp
../CopyAsyncOperation.cpp
../CopyContextReceiver.cpp
../CopySender.cpp
../EnumOperators.cpp
../HealthReportType.cpp
../MustCatchupEnum.cpp
../OperationQueue.cpp
../OperationQueueEventSource.cpp
../OperationStream.cpp
../OperationStream.GetOperationAsyncOperation.cpp
../PrimaryReplicator.BuildIdleAsyncOperation.cpp
../PrimaryReplicator.CatchupAsyncOperation.cpp
../PrimaryReplicator.CloseAsyncOperation.cpp
../PrimaryReplicator.cpp
../PrimaryReplicator.ReplicateAsyncOperation.cpp
../PrimaryReplicator.UpdateEpochAsyncOperation.cpp
../REInternalSettings.cpp
../ReliableOperationSender.cpp
../RemoteSession.cpp
../RemoteSession.EstablishCopyAsyncOperation.cpp
../REPerformanceCounters.cpp
../ReplicaInformation.cpp
../ReplicaManager.cpp
../ReplicationDemuxer.cpp
../ReplicationEndpointId.cpp
../ReplicationQueueManager.cpp
../ReplicationSession.cpp
../ReplicationTransport.cpp
../Replicator.BuildIdleAsyncOperation.cpp
../Replicator.CatchupReplicaSetAsyncOperation.cpp
../Replicator.ChangeRoleAsyncOperation.cpp
../Replicator.CloseAsyncOperation.cpp
../Replicator.cpp
../ReplicatorEventSource.cpp
../Replicator.OnDatalossAsyncOperation.cpp
../Replicator.OpenAsyncOperation.cpp
../Replicator.ReplicateAsyncOperation.cpp
../ReplicatorState.cpp
../Replicator.UpdateEpochAsyncOperation.cpp
../SecondaryCopyReceiver.cpp
../SecondaryReplicationReceiver.cpp
../SecondaryReplicatorTraceHandler.cpp
../SecondaryReplicatorTraceInfo.cpp
../SecondaryReplicator.CloseAsyncOperation2.cpp
../SecondaryReplicator.CloseAsyncOperation.cpp
../SecondaryReplicator.cpp
../SecondaryReplicator.DrainQueueAsyncOperation.cpp
../SecondaryReplicator.UpdateEpochAsyncOperation.cpp
../standarddeviation.cpp
)

include_directories("..")
include_directories("../pch")

add_library(objects_replication OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set(replication_modules "${CMAKE_SOURCE_DIR}/opensf/modules/replication")
    add_library(SfReplicationModules OBJECT)
    set_property(TARGET objects_replication SfReplicationModules PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(SfReplicationModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES
            "${replication_modules}/contracts.cppm"
            "${replication_modules}/events.cppm"
            "${replication_modules}/operations.cppm"
            "${replication_modules}/proxies.cppm")
    target_link_libraries(objects_replication PRIVATE SfReplicationModules)
    target_sources(objects_replication PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES
            "${replication_modules}/diagnostics.cppm"
            "${replication_modules}/engine.cppm")
    set_source_files_properties("${replication_modules}/diagnostics.cppm" "${replication_modules}/events.cppm"
        "${replication_modules}/contracts.cppm"
        "${replication_modules}/operations.cppm"
        "${replication_modules}/proxies.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    set_property(TARGET objects_replication PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_import_serialization(
        ../AckSender.cpp
        ../ApiMonitoringWrapper.cpp
        ../BatchedHealthReporter.cpp
        ../ComOperationStream.cpp
        ../ComOperationStream.GetOperationOperation.cpp
        ../CopyAsyncOperation.cpp
        ../CopyContextReceiver.cpp
        ../CopySender.cpp
        ../ReliableOperationSender.cpp
        ../ReplicationEndpointId.cpp)
else()
    add_precompiled_header(objects_replication ../stdafx.h)
endif()
add_library(${lib_Replication} STATIC $<TARGET_OBJECTS:objects_replication>)
if(BUILD_SF_NATIVE)
    target_link_libraries(${lib_Replication} PUBLIC SfReplicationModules)
endif()


set_target_properties(${lib_Replication} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 
