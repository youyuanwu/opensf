set( LINUX_SOURCES
    ./ServerWrapper.cpp
)

include_directories(".")

add_library(objects_AadWrapperServer OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_property(TARGET objects_AadWrapperServer PROPERTY CXX_SCAN_FOR_MODULES ON)
else()
    target_sources(objects_AadWrapperServer PRIVATE ./stdafx.cpp)
    add_precompiled_header(objects_AadWrapperServer ./stdafx.h)
endif()
add_library(${lib_AadWrapperServer} STATIC $<TARGET_OBJECTS:objects_AadWrapperServer>)

set_target_properties(${lib_AadWrapperServer} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
