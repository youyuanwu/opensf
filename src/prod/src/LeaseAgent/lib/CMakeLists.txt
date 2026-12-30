set( LINUX_SOURCES
  ../DummyLeaseDriver.cpp
  ../LeaseAgent.cpp
  ../LeaseAgentEventSource.cpp
  ../LeaseConfig.cpp
  ../LeasePartner.cpp
)

include_directories("..")

if(WIN32)
    list(APPEND LINUX_SOURCES ../LeaseAgent.Windows.cpp)
else()
    list(APPEND LINUX_SOURCES ../LeaseAgent.Linux.cpp)
endif()

add_library(objects_LeaseAgent OBJECT ${LINUX_SOURCES})
add_library(${lib_LeaseAgent} STATIC $<TARGET_OBJECTS:objects_LeaseAgent>)

if(BUILD_SF_NATIVE)
    set_property(TARGET objects_LeaseAgent PROPERTY CXX_COMPILER_LAUNCHER "")
    set_property(TARGET objects_LeaseAgent PROPERTY CXX_SCAN_FOR_MODULES ON)
    target_sources(objects_LeaseAgent PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/lease/events.cppm")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/lease/events.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    set(lease_agent_modules opensf::os_module opensf::lease_api_module
        opensf::win32_errors_module opensf::win32_records_module)
    target_link_libraries(objects_LeaseAgent PRIVATE Transport ${lease_agent_modules})
    target_link_libraries(${lib_LeaseAgent} PUBLIC Lease PRIVATE ${lease_agent_modules})
else()
    include_directories("../pch")
    add_precompiled_header(objects_LeaseAgent ../stdafx.h)
endif()

set_target_properties(${lib_LeaseAgent} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

