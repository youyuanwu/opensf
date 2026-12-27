set( LINUX_SOURCES
  ResourceMonitorServiceConfig.cpp
)

include_directories(".")

add_library(objects_ResourceMonitorConfig OBJECT ${LINUX_SOURCES})
if(NOT BUILD_SF_NATIVE)
    target_sources(objects_ResourceMonitorConfig PRIVATE stdafx.cpp)
    add_precompiled_header(objects_ResourceMonitorConfig stdafx.h FORCEINCLUDE)
endif()
add_library(${lib_ResourceMonitorConfig} STATIC $<TARGET_OBJECTS:objects_ResourceMonitorConfig>)
 
set_target_properties(${lib_ResourceMonitorConfig} PROPERTIES
     ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 
