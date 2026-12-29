set(NATIVE_SOURCES
  ../FaultyFileLog.cpp
  ../NotificationKey.cpp
  ../NotificationKeyComparer.cpp
  ../RecoveredOrCopiedCheckpointState.cpp
)

set(LOG_SOURCES
  ../DrainingStream.cpp
  ../LoggedRecords.cpp
  ../LogReaderRange.cpp
  ../LogRecordsMap.cpp
  ../MemoryLog.cpp
  ../MemoryLogReadStream.cpp
  ../PeriodicCheckpointTruncationState.cpp
  ../RoleContextDrainState.cpp
  ../TransactionMap.cpp
  ../VersionManager.cpp
  ../VersionManagerFactory.cpp
)

set(RECOVERY_SOURCES
  ../BackupLogFile.cpp
  ../BackupLogFileAsyncEnumerator.cpp
  ../BackupLogFileProperties.cpp
  ../CheckpointManager.cpp
  ../CopyStream.cpp
  ../EventSource.cpp
  ../FileLogManager.cpp
  ../FlushedRecordInfo.cpp
  ../IncrementalBackupLogRecordsAsyncEnumerator.cpp
  ../KLogManager.cpp
  ../LogManager.cpp
  ../LogRecordsDispatcher.cpp
  ../LogTruncationManager.cpp
  ../MemoryLogManager.cpp
  ../OperationProcessor.cpp
  ../ParallelLogRecordsDispatcher.cpp
  ../PhysicalLogWriter.cpp
  ../PhysicalLogWriterCallbackManager.cpp
  ../RecoveryManager.cpp
  ../ReplicatedLogManager.cpp
  ../ReplicatorBackup.cpp
  ../SecondaryDrainManager.cpp
  ../SerialLogRecordsDispatcher.cpp
  ../TransactionManager.cpp
  ../TruncateTailManager.cpp
)

set(BACKUP_SOURCES
  ../BackupFolderInfo.cpp
  ../BackupManager.cpp
  ../BackupMetadataFile.cpp
  ../BackupMetadataFileProperties.cpp
  ../LoggingReplicatorFactory.cpp
  ../LoggingReplicatorImpl.cpp
)

set(LINUX_SOURCES
  ../IStateProvider.cpp
  ../StateProvider.cpp
)

include_directories("..")
include_directories("../../../../ktllogger/sys/inc")
include_directories("../../../../ktllogger/sys/ktlshim")

add_library(objects_LoggingReplicator OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_target_properties(objects_LoggingReplicator PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    add_library(objects_LoggingReplicatorNative OBJECT ${NATIVE_SOURCES})
    add_library(objects_LoggingReplicatorLog OBJECT ${LOG_SOURCES})
    opensf_storage_objects(objects_LoggingReplicatorRecovery ${RECOVERY_SOURCES})
    opensf_storage_policy_objects(objects_LoggingReplicatorBackup ${BACKUP_SOURCES})
    opensf_replicator_includes(objects_LoggingReplicatorRecovery)
    opensf_replicator_includes(objects_LoggingReplicatorBackup)
    set_target_properties(objects_LoggingReplicatorNative PROPERTIES
        OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON)
    set_target_properties(objects_LoggingReplicatorLog PROPERTIES
        OPENSF_SDK_MODULES_ONLY TRUE CXX_SCAN_FOR_MODULES ON)
    set_property(TARGET objects_LoggingReplicatorNative objects_LoggingReplicatorLog
        PROPERTY INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/opensf/include"
        "${PROJECT_SOURCE_DIR}/src"
        "${PROJECT_SOURCE_DIR}/ktl/src/inc"
        "${PROJECT_SOURCE_DIR}/ktl/src/linuxinc")
    target_link_libraries(objects_LoggingReplicatorLog PRIVATE SfFormatting)
else()
    target_sources(objects_LoggingReplicator PRIVATE ${NATIVE_SOURCES} ${LOG_SOURCES} ${RECOVERY_SOURCES} ${BACKUP_SOURCES})
    add_precompiled_header(objects_LoggingReplicator ../stdafx.h)
endif()

add_library(${lib_LoggingReplicator} STATIC $<TARGET_OBJECTS:objects_LoggingReplicator>)
if(BUILD_SF_NATIVE)
    target_sources(${lib_LoggingReplicator} PRIVATE
        $<TARGET_OBJECTS:objects_LoggingReplicatorNative>
        $<TARGET_OBJECTS:objects_LoggingReplicatorRecovery>
        $<TARGET_OBJECTS:objects_LoggingReplicatorBackup>
        $<TARGET_OBJECTS:objects_LoggingReplicatorLog>)
endif()
target_link_libraries(${lib_LoggingReplicator}
    ${lib_LogRecordLib}
    ${lib_txnreplicator_common}
    ${lib_data_utilities}
    ${lib_LogicalLog}
    ${lib_TestHooks}
    ${KtlLoggerUser}
    ${Ktlfull}
    )

set_target_properties(${lib_LoggingReplicator} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

