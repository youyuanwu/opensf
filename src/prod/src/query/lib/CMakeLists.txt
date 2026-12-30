set( LINUX_SOURCES
    ../QueryAddress.cpp
    ../QueryAddresses.cpp
    ../QueryAddressGenerator.cpp
    ../QueryConfig.cpp
    ../QueryEventSource.cpp
    ../QueryGateway.cpp
    ../QueryMessageHandler.cpp
    ../QueryMessageUtility.cpp
    ../QueryMessage.cpp
    ../QuerySpecification.cpp
    ../QuerySpecificationStore.cpp
    ../GetApplicationListQuerySpecification.cpp
    ../GetApplicationPagedListDeployedOnNodeQuerySpecification.cpp
    ../GetNodeListQuerySpecification.cpp
    ../GetApplicationServiceListQuerySpecification.cpp
    ../GetReplicaResourceListQuerySpecification.cpp
    ../GetServicePartitionReplicaListQuerySpecification.cpp
    ../GetServicePartitionListQuerySpecification.cpp
    ../GetSystemServiceListQuerySpecification.cpp
    ../SwapReplicaQuerySpecificationHelper.cpp
    ../GetUnplacedReplicaInformationQuerySpecificationHelper.cpp
    ../GetServiceNameQuerySpecificationHelper.cpp
    ../ParallelQuerySpecification.cpp
    ../GetDeployedCodePackageParallelQuerySpecification.cpp
    ../GetApplicationResourceListQuerySpecification.cpp
    ../GetServiceResourceListQuerySpecification.cpp
    ../GetContainerCodePackageLogsQuerySpecification.cpp
)

include_directories("..")

add_library(objects_Query OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_target_properties(objects_Query PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    opensf_import_serialization(../QueryAddress.cpp ../QueryAddresses.cpp ../QueryAddressGenerator.cpp)
    target_sources(objects_Query PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/query/address.cppm"
              "${CMAKE_SOURCE_DIR}/opensf/modules/query/specifications.cppm")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/query/address.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
else()
    add_precompiled_header(objects_Query ../stdafx.h)
endif()

add_library(${lib_Query} STATIC $<TARGET_OBJECTS:objects_Query>)

set_target_properties(${lib_Query} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

