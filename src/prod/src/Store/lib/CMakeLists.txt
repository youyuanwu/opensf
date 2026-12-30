set( LINUX_SOURCES
../AtomicOperation.cpp
../AzureStorageClient_Linux.cpp
../BackupRestoreData.cpp
../ComCopyContextEnumerator.cpp
../ComCopyOperationEnumerator.cpp
../ComReplicatedOperationData.cpp
../Constants.cpp
../CopyStatistics.cpp
../CopyType.cpp
../DeadlockDetector.cpp
../EseLocalStoreSettings.cpp
../FabricTimeController.cpp
../FabricTimeData.cpp
../FileStreamFullCopyContext.cpp
../FileStreamFullCopyManager.cpp
../FullCopyMode.cpp
../KeyValueStoreEnumeratorBase.cpp
../KeyValueStoreItemEnumerator.cpp
../KeyValueStoreItemMetadataEnumerator.cpp
../KeyValueStoreItemMetadataResult.cpp
../KeyValueStoreItemResult.cpp
../KeyValueStoreQueryResultWrapper.cpp
../KeyValueStoreReplica.cpp
../KeyValueStoreReplicaFactory.cpp
../KeyValueStoreTransaction.cpp
../LocalStoreIncrementalBackupData.cpp
../MigrationInitData.cpp
../OpenLocalStoreJobQueue.cpp
../PartialCopyProgressData.cpp
../PartitionedReplicaId.cpp
../ProgressVectorData.cpp
../ReplicaActivityId.cpp
../ReplicatedStore.BackupAsyncOperation.cpp
../ReplicatedStore.ChangeRoleAsyncOperation.cpp
../ReplicatedStore.cpp
../ReplicatedStore.Enumeration.cpp
../ReplicatedStore.HealthTracker.cpp
../ReplicatedStore.NotificationManager.cpp
../ReplicatedStore.OnDataLossAsyncOperation.cpp
../ReplicatedStore.OpenAsyncOperation.cpp
../ReplicatedStore.RestoreAsyncOperation.cpp
../ReplicatedStore.SecondaryPump.cpp
../ReplicatedStore.SimpleTransaction.cpp
../ReplicatedStore.SimpleTransactionGroup.cpp
../ReplicatedStore.StateMachine.cpp
../ReplicatedStore.Transaction.cpp
../ReplicatedStore.TransactionBase.cpp
../ReplicatedStore.TransactionReplicator.cpp
../ReplicatedStore.TransactionReplicator.ThrottleState.cpp
../ReplicatedStore.TransactionReplicator.ThrottleStateMachine.cpp
../ReplicatedStore.TransactionTracker.cpp
../ReplicatedStore.UpdateEpochAsyncOperation.cpp
../ReplicatedStoreEnumeratorBase.cpp
../replicatedstoreevent.cpp
../ReplicatedStoreEventSource.cpp
../ReplicatedStoreSettings.cpp
../replicatedstorestate.cpp
../ReplicationOperationType.cpp
../ScopedActiveBackupState.cpp
../SecondaryNotificationMode.cpp
../StoreBackupOption.cpp
../StoreConfig.cpp
../StoreCounters.cpp
../StoreData.cpp
../StoreFactory.cpp
../StoreTransactionTemplate.cpp
../TombstoneData.cpp
../TransactionSettings.cpp
../TSChangeHandler.cpp
../TSComponent.cpp
../TSEnumeration.cpp
../TSEnumerationBase.cpp
../TSLocalStore.cpp
../TSReplicatedStore.cpp
../TSReplicatedStoreSettings.cpp
../TSTransaction.cpp
../TSUnitTestStore.cpp
)

include_directories("..")

add_library(objects_store OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set(store_modules "${CMAKE_SOURCE_DIR}/opensf/modules/store")
    add_library(SfStoreRuntime OBJECT)
    target_link_libraries(SfStoreRuntime PUBLIC opensf::fabricruntime_module)
    target_sources(SfStoreRuntime PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${store_modules}/runtime.cppm")
    set(store_interfaces
        "${store_modules}/config.cppm"
        "${store_modules}/diagnostics.cppm"
        "${store_modules}/events.cppm"
        "${store_modules}/lifecycle.cppm"
        "${store_modules}/records.cppm")
    set_property(TARGET objects_store SfStoreRuntime PROPERTY CXX_COMPILER_LAUNCHER "")
    target_link_libraries(objects_store PRIVATE SfServiceModelModules SfStoreRuntime)
    target_sources(objects_store PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES ${store_interfaces})
    set_source_files_properties("${store_modules}/config.cppm" "${store_modules}/events.cppm"
        "${store_modules}/runtime.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    set_property(TARGET objects_store PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_import_serialization(
        ../FileStreamFullCopyContext.cpp
        ../FileStreamFullCopyManager.cpp
        ../OpenLocalStoreJobQueue.cpp
        ../ReplicaActivityId.cpp
        ../ReplicatedStore.BackupAsyncOperation.cpp
        ../ReplicatedStore.StateMachine.cpp
        ../ReplicatedStoreEventSource.cpp
        ../StoreData.cpp)
else()
    add_precompiled_header(objects_store ../stdafx.h)
endif()
add_library(${lib_Store} STATIC $<TARGET_OBJECTS:objects_store>)
if(BUILD_SF_NATIVE)
    target_link_libraries(${lib_Store} PRIVATE SfStoreRuntime opensf::fabricruntime_internal_module)
endif()


set_target_properties(${lib_Store} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 
