set( LINUX_SOURCES
  ../FabricNode.cpp
)

include_directories("..")

add_library(objects_FabricNode OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_property(TARGET objects_FabricNode PROPERTY CXX_SCAN_FOR_MODULES ON)
    target_compile_definitions(objects_FabricNode PRIVATE SF_PROCESS_ONLY_HOSTING SF_TCP_ONLY_GATEWAY)
else()
    add_precompiled_header(objects_FabricNode ../stdafx.h)
endif()
add_library(${lib_FabricNode} STATIC $<TARGET_OBJECTS:objects_FabricNode>)

set_target_properties(${lib_FabricNode} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

