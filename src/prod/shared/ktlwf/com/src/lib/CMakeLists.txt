set( LINUX_SOURCES
  ../KComAdapter.cpp
  ../KComUtility.cpp
  ../AsyncCallInAdapter.cpp
  ../FabricAsyncContextBase.cpp
  ../FabricAsyncServiceBase.cpp
  ../AsyncCalloutAdapter.cpp
)

include_directories("..")
include_directories("../../inc")
include_directories("../pch")

add_library(objects_kcomadapter OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    target_link_libraries(objects_kcomadapter PRIVATE SfStorageContracts)
    target_compile_definitions(objects_kcomadapter PRIVATE OPENSF_IMPORT_STORAGE_OPERATIONS)
    set_target_properties(objects_kcomadapter PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
else()
    add_precompiled_header(objects_kcomadapter ../stdafx.h)
endif()

add_library(${lib_KComAdapter} STATIC $<TARGET_OBJECTS:objects_kcomadapter>)
if(BUILD_SF_NATIVE)
    target_link_libraries(${lib_KComAdapter} PRIVATE SfStorageContracts)
endif()

set_target_properties(${lib_KComAdapter} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
