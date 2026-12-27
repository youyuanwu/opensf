set( LINUX_SOURCES
    ../ComAsyncOperationCallbackTestHelper.cpp
    ../TestComCodePackageActivationContext.cpp
    ../TestComStatefulServicePartition.cpp
    ../TestRuntimeFolders.cpp
    ../TestStatefulServicePartition.cpp
)

include_directories("..")

add_library(objects_data_testcommon OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_target_properties(objects_data_testcommon PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
else()
    add_precompiled_header(objects_data_testcommon ../stdafx.h)
endif()

add_library(${lib_data_testcommon} STATIC $<TARGET_OBJECTS:objects_data_testcommon>)

set_target_properties(${lib_data_testcommon} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

