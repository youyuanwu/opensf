set( LINUX_SOURCES
  ../ApiDefinitions.cpp
)

include_directories("..")

add_library(objects_ApiDefinitions OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_property(TARGET objects_ApiDefinitions PROPERTY CXX_SCAN_FOR_MODULES ON)
else()
    add_precompiled_header(objects_ApiDefinitions ../stdafx.h)
endif()
add_library(${lib_ApiDefinitions} STATIC $<TARGET_OBJECTS:objects_ApiDefinitions>)

set_target_properties(${lib_ApiDefinitions} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

