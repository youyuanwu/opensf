set( LINUX_SOURCES
    ../FabricGateway.cpp
)

include_directories("..")
 

add_library(objects_FabricGateway OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_property(TARGET objects_FabricGateway PROPERTY CXX_SCAN_FOR_MODULES ON)
    target_compile_definitions(objects_FabricGateway PRIVATE SF_TCP_ONLY_GATEWAY)
else()
    add_precompiled_header(objects_FabricGateway ../stdafx.h)
endif()
add_library(${lib_FabricGateway} STATIC $<TARGET_OBJECTS:objects_FabricGateway>)

set_target_properties(${lib_FabricGateway} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 
