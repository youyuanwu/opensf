set( LINUX_SOURCES
    ../ApiSignalHelper.cpp
    ../EnvironmentVariables.cpp
    ../FaultInjector.cpp
    ../Signal.cpp
   )

include_directories("..")

add_library(objects_TestHooks OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_property(TARGET objects_TestHooks PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_import_serialization(../FaultInjector.cpp)
else()
    add_precompiled_header(objects_TestHooks ../stdafx.h)
endif()
add_library(${lib_TestHooks} STATIC $<TARGET_OBJECTS:objects_TestHooks>)

set_target_properties(${lib_TestHooks} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

