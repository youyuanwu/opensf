set( LINUX_SOURCES
  ../ApiMonitoringWrapper.cpp
  ../AtomicOperation.cpp
  ../AtomicRedoOperation.cpp
  ../BackupInfo.cpp
  ../BackupVersion.cpp
  ../CompletionTask.cpp
  ../EnumerationCompletionResult.cpp
  ../Epoch.cpp
  ../LockContext.cpp
  ../IOperationDataStream.cpp
  ../OperationContext.cpp
  ../OperationDataStream.cpp
  ../RecoveryInformation.cpp
  ../StateProviderInfo.cpp
  ../Transaction.cpp
  ../TransactionBase.cpp
  ../TransactionState.cpp
  ../TransactionStateMachine.cpp
  ../TREventSource.cpp
  ../IOMonitor.cpp
  ../TRInternalSettings.cpp
  ../TRPerformanceCounters.cpp
  ../SLInternalSettings.cpp
  ../TryRemoveVersionResult.cpp
)

include_directories("..")

add_library(objects_txnreplicator_common OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_target_properties(objects_txnreplicator_common PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    target_sources(objects_txnreplicator_common PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/data/versions.cppm")
else()
    add_precompiled_header(objects_txnreplicator_common ../stdafx.h)
endif()

add_library(${lib_txnreplicator_common} STATIC $<TARGET_OBJECTS:objects_txnreplicator_common>)
target_link_libraries(${lib_txnreplicator_common}
    ${lib_data_utilities}
    ${Ktlfull}
    )

set_target_properties(${lib_txnreplicator_common} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

