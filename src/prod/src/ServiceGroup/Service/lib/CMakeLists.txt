set( LINUX_SOURCES
  ../ServiceGroup.AsyncOperations.cpp
  ../ServiceGroup.Public.cpp
  ../ServiceGroup.ServiceBase.cpp
  ../ServiceGroup.ServiceBaseUnit.cpp
  ../ServiceGroup.StatefulService.cpp
  ../ServiceGroup.StatefulServiceUnit.cpp
  ../ServiceGroup.StatelessService.cpp
  ../ServiceGroup.StatelessServiceUnit.cpp
  ../ServiceGroup.AtomicGroup.cpp
  ../ServiceGroup.OperationStream.cpp
  ../ServiceGroup.OperationDataStream.cpp
  ../ServiceGroup.OperationExtendedBuffer.cpp
  ../ServiceGroup.Runtime.cpp
  ../ServiceGroup.ReplicatorSettings.cpp
  ../ServiceGroup.ServiceGroupCommonEventSource.cpp
  ../ServiceGroup.ServiceGroupReplicationEventSource.cpp
  ../ServiceGroup.ServiceGroupStatefulEventSource.cpp
  ../ServiceGroup.ServiceGroupStatefulMemberEventSource.cpp
  ../ServiceGroup.ServiceGroupStatelessEventSource.cpp
  ../ServiceGroup.ServiceGroupStatelessMemberEventSource.cpp
  ../ServiceGroup.PerformanceCounters.cpp
)

include_directories("..")

add_library(objects_ServiceGroup OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    add_library(SfServiceGroupContracts OBJECT)
    set_property(TARGET SfServiceGroupContracts PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(SfServiceGroupContracts PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/servicegroup/contracts.cppm")
    target_compile_definitions(SfServiceGroupContracts INTERFACE OPENSF_IMPORT_SERVICE_GROUP)
    target_link_libraries(objects_ServiceGroup PRIVATE SfServiceGroupContracts)
    set_property(TARGET objects_ServiceGroup PROPERTY CXX_SCAN_FOR_MODULES ON)
else()
    add_precompiled_header(objects_ServiceGroup ../stdafx.h)
endif()
add_library(${lib_ServiceGroup} STATIC $<TARGET_OBJECTS:objects_ServiceGroup>)
if(BUILD_SF_NATIVE)
    target_link_libraries(${lib_ServiceGroup} PRIVATE SfServiceGroupContracts)
endif()

set_target_properties(${lib_ServiceGroup} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

