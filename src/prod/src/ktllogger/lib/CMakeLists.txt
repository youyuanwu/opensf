add_definitions(-DUPASSTHROUGH=1)

set( LINUX_SOURCES
    ../KtlLoggerConfig.cpp
    ../KtlLoggerNode.cpp
    ../SharedLogSettings.cpp
)

include_directories("..")
include_directories("../sys/inc")
include_directories("../sys/ktlshim")
include_directories("../..")
include_directories("../pch")

add_library(objects_KtlLoggerNode OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_target_properties(objects_KtlLoggerNode PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    add_library(objects_KtlLoggerInit OBJECT ../ktlloggerktl.cpp)
    add_library(objects_KtlLoggerConstants OBJECT ../Constants.cpp)
    set_target_properties(objects_KtlLoggerInit PROPERTIES OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON)
    target_link_libraries(objects_KtlLoggerInit PRIVATE KtlFoundation)
    set_target_properties(objects_KtlLoggerConstants PROPERTIES OPENSF_SDK_MODULES_ONLY TRUE CXX_SCAN_FOR_MODULES ON)
    set_property(TARGET objects_KtlLoggerInit objects_KtlLoggerConstants PROPERTY INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/opensf/include"
        "${PROJECT_SOURCE_DIR}/src"
        "${PROJECT_SOURCE_DIR}/ktl/src/inc"
        "${PROJECT_SOURCE_DIR}/ktl/src/logger/inc")
    target_link_libraries(objects_KtlLoggerConstants PRIVATE SfFormatting)
else()
    target_sources(objects_KtlLoggerNode PRIVATE ../Constants.cpp ../ktlloggerktl.cpp)
    add_precompiled_header(objects_KtlLoggerNode ../stdafx.h)
endif()
add_library(${lib_KtlLoggerNode} STATIC $<TARGET_OBJECTS:objects_KtlLoggerNode>)
if(BUILD_SF_NATIVE)
    target_sources(${lib_KtlLoggerNode} PRIVATE
        $<TARGET_OBJECTS:objects_KtlLoggerInit>
        $<TARGET_OBJECTS:objects_KtlLoggerConstants>)
endif()

set_target_properties(${lib_KtlLoggerNode} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

