set( LINUX_SOURCES
    ../ComOperationDataStream.cpp
    ../ComProxyDataLossHandler.cpp
    ../ComProxyOperation.cpp
    ../ComProxyOperationDataStream.cpp
    ../ComProxyOperationStream.cpp
    ../ComProxyStateProvider2Factory.cpp
    ../ComProxyStateReplicator.cpp
    ../ComStateProvider.cpp
    ../ComTransactionalReplicator.cpp
    ../ComTransactionalReplicatorFactory.cpp
    ../RuntimeFolders.cpp
)
if(NOT BUILD_SF_NATIVE)
    list(APPEND LINUX_SOURCES ../ITransactionalReplicatorFactory.cpp
        ../TransactionalReplicator.cpp ../TransactionalReplicatorSettings.Test.cpp)
endif()

include_directories("..")
include_directories("../../../ktllogger/sys/ktlshim")
include_directories("../../../ktllogger/sys/inc")

add_library(objects_TransactionalReplicator OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    add_library(SfStorageContracts STATIC)
    set_property(TARGET SfStorageContracts PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(SfStorageContracts PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/storage/operations.cppm"
              "${CMAKE_SOURCE_DIR}/opensf/modules/storage/contracts.cppm")
    target_link_libraries(objects_TransactionalReplicator PRIVATE SfStorageContracts)
    target_compile_definitions(objects_TransactionalReplicator PRIVATE OPENSF_IMPORT_STORAGE_OPERATIONS)
    opensf_storage_policy_objects(objects_TransactionalReplicatorCore
        ../ITransactionalReplicatorFactory.cpp ../TransactionalReplicator.cpp)
    opensf_replicator_includes(objects_TransactionalReplicatorCore)
    set_target_properties(objects_TransactionalReplicator PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
else()
    add_precompiled_header(objects_TransactionalReplicator ../stdafx.h)
endif()

add_library(${lib_TransactionalReplicator} STATIC $<TARGET_OBJECTS:objects_TransactionalReplicator>)
if(BUILD_SF_NATIVE)
    target_sources(${lib_TransactionalReplicator} PRIVATE $<TARGET_OBJECTS:objects_TransactionalReplicatorCore>)
    target_link_libraries(${lib_TransactionalReplicator} $<LINK_ONLY:SfStorageContracts>)
endif()
target_link_libraries(${lib_TransactionalReplicator}
    ${lib_statemanager}
    ${lib_LoggingReplicator}
    ${lib_TestHooks}
    ${lib_data_utilities}
    ${lib_KComAdapter}
    ${lib_KtlLoggerShimUnify}
    ${KtlLoggerUser}
    ${Ktlfull}
    )

set_target_properties(${lib_TransactionalReplicator} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

