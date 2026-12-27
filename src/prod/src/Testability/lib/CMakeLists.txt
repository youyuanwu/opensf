set( LINUX_SOURCES
    ../TestabilityConfig.cpp
    ../TestabilitySubsystem.cpp
    ../UnreliableLeaseHelper.cpp
    ../UnreliableTransportHelper.cpp
    ../NodeLevelHealthReportHelper.cpp
)

include_directories("..")

add_library(objects_Testability OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_property(TARGET objects_Testability PROPERTY CXX_SCAN_FOR_MODULES ON)
    set_source_files_properties(../TestabilityConfig.cpp PROPERTIES CXX_SCAN_FOR_MODULES OFF)
else()
    target_sources(objects_Testability PRIVATE ../stdafx.cpp)
    add_precompiled_header(objects_Testability ../stdafx.h)
endif()

add_library(${lib_Testability} STATIC $<TARGET_OBJECTS:objects_Testability>)

set_target_properties(${lib_Testability} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

