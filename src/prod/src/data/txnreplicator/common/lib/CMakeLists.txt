set(NATIVE_SOURCES
  ../CompletionTask.cpp
  ../LockContext.cpp
  ../OperationContext.cpp
  ../RecoveryInformation.cpp
  ../StateProviderInfo.cpp
)

set(TRANSACTION_SOURCES
  ../AtomicOperation.cpp
  ../AtomicRedoOperation.cpp
  ../BackupVersion.cpp
  ../EnumerationCompletionResult.cpp
  ../Epoch.cpp
  ../Transaction.cpp
  ../TransactionBase.cpp
  ../TransactionState.cpp
  ../TransactionStateMachine.cpp
  ../TryRemoveVersionResult.cpp
)

set(ADAPTER_SOURCES
  ../IOperationDataStream.cpp
  ../OperationDataStream.cpp
)

set(SETTINGS_SOURCES
  ../SLInternalSettings.cpp
  ../TRInternalSettings.cpp
)

include_directories("..")

add_library(objects_txnreplicator_common OBJECT ${ADAPTER_SOURCES})

if(BUILD_SF_NATIVE)
    set_target_properties(objects_txnreplicator_common PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    add_library(objects_txnreplicator_common_native OBJECT ${NATIVE_SOURCES})
    opensf_storage_objects(objects_txnreplicator_monitoring
        ../ApiMonitoringWrapper.cpp ../IOMonitor.cpp ../TREventSource.cpp ../TRPerformanceCounters.cpp)
    opensf_storage_policy_objects(objects_txnreplicator_backup ../BackupInfo.cpp)
    opensf_storage_policy_objects(objects_txnreplicator_settings ${SETTINGS_SOURCES})
    opensf_replicator_includes(objects_txnreplicator_settings)
    add_library(objects_txnreplicator_common_transactions OBJECT ${TRANSACTION_SOURCES})
    set_target_properties(objects_txnreplicator_common_native PROPERTIES
        OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON)
    set_target_properties(objects_txnreplicator_common_transactions PROPERTIES
        OPENSF_SDK_MODULES_ONLY TRUE CXX_SCAN_FOR_MODULES ON)
    set_property(TARGET objects_txnreplicator_common_native objects_txnreplicator_common_transactions
        PROPERTY INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/opensf/include"
        "${PROJECT_SOURCE_DIR}/src"
        "${PROJECT_SOURCE_DIR}/ktl/src/inc"
        "${PROJECT_SOURCE_DIR}/ktl/src/linuxinc")
    target_link_libraries(objects_txnreplicator_common_transactions PRIVATE SfFormatting)
    target_sources(objects_txnreplicator_common_transactions PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/data/versions.cppm")
else()
    target_sources(objects_txnreplicator_common PRIVATE ${NATIVE_SOURCES} ${TRANSACTION_SOURCES} ${SETTINGS_SOURCES}
        ../ApiMonitoringWrapper.cpp ../IOMonitor.cpp ../TREventSource.cpp ../TRPerformanceCounters.cpp ../BackupInfo.cpp)
    add_precompiled_header(objects_txnreplicator_common ../stdafx.h)
endif()

add_library(${lib_txnreplicator_common} STATIC $<TARGET_OBJECTS:objects_txnreplicator_common>)
if(BUILD_SF_NATIVE)
    target_sources(${lib_txnreplicator_common} PRIVATE
        $<TARGET_OBJECTS:objects_txnreplicator_common_native>
        $<TARGET_OBJECTS:objects_txnreplicator_monitoring>
        $<TARGET_OBJECTS:objects_txnreplicator_backup>
        $<TARGET_OBJECTS:objects_txnreplicator_settings>
        $<TARGET_OBJECTS:objects_txnreplicator_common_transactions>)
endif()
target_link_libraries(${lib_txnreplicator_common}
    ${lib_data_utilities}
    ${Ktlfull}
    )

set_target_properties(${lib_txnreplicator_common} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

