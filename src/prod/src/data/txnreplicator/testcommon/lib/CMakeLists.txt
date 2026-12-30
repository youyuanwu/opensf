set( LINUX_SOURCES
    ../NoopStateProvider.cpp
    ../NoopStateProviderFactory.cpp
    ../TestAsyncOnDataLossContext.cpp
    ../TestBackupAsyncOperation.cpp
    ../TestBackupCallbackHandler.cpp
    ../TestComStateProviderFactory.cpp
    ../TestDataLossHandler.cpp
    ../TestOperationDataStream.cpp
    ../TestComProxyDataLossHandler.cpp
    ../TestLockContext.cpp
    ../TestRestoreAsyncOperation.cpp
    ../TestStateProvider.cpp
    ../TestStateProvider.UndoOperationData.cpp
    ../TestStateProviderFactory.cpp
    ../TestStateProviderProperties.cpp
    ../VersionedState.cpp
)

include_directories("..")

add_library(objects_txnreplicator_testcommon OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    target_link_libraries(objects_txnreplicator_testcommon PRIVATE SfStorageContracts)
    target_compile_definitions(objects_txnreplicator_testcommon PRIVATE OPENSF_IMPORT_STORAGE_OPERATIONS)
    set_target_properties(objects_txnreplicator_testcommon PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
else()
    add_precompiled_header(objects_txnreplicator_testcommon ../stdafx.h)
endif()

add_library(${lib_txnreplicator_testcommon} STATIC $<TARGET_OBJECTS:objects_txnreplicator_testcommon>)
if(BUILD_SF_NATIVE)
    target_link_libraries(${lib_txnreplicator_testcommon} PRIVATE SfStorageContracts)
endif()

set_target_properties(${lib_txnreplicator_testcommon} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

