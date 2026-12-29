add_definitions(-DUPASSTHROUGH=1)

set(NATIVE_SOURCES
  ../KtlLoggerMode.cpp
  ../LogCreationFlags.cpp
  ../FakeLogManager.cpp
  ../FakePhysicalLog.cpp
  ../FileLogicalLog.cpp
  ../FileLogicalLogReadStream.cpp
  ../LogicalLogKIoBufferStream.cpp
  ../LogicalLogReadTask.cpp
)

set( LINUX_SOURCES
  ../LogicalLogBuffer.cpp
  ../LogicalLogStream.cpp
  ../PhysicalLog.cpp
  ../PhysicalLogHandle.cpp
  ../LogicalLog.cpp
  ../LogManager.cpp
  ../LogManagerHandle.cpp
)

include_directories("..")
include_directories("../../../ktllogger/sys/inc")
include_directories("../../../ktllogger/sys/ktlshim")


add_library(objects_LogicalLog OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_target_properties(objects_LogicalLog PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON OPENSF_SDK_MODULES_ONLY TRUE)
    target_link_libraries(objects_LogicalLog PRIVATE SfFormatting)
    add_library(objects_LogicalLogNative OBJECT ${NATIVE_SOURCES})
    set_target_properties(objects_LogicalLogNative PROPERTIES
        OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON)
    set_property(TARGET objects_LogicalLogNative objects_LogicalLog PROPERTY INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/opensf/include"
        "${PROJECT_SOURCE_DIR}/src"
        "${PROJECT_SOURCE_DIR}/ktl/src/inc"
        "${PROJECT_SOURCE_DIR}/ktl/src/linuxinc"
        "${PROJECT_SOURCE_DIR}/ktl/src/logger/inc")
    target_include_directories(objects_LogicalLog PRIVATE
        "${PROJECT_SOURCE_DIR}/shared" "${PROJECT_SOURCE_DIR}/shared/serialization/inc")
    target_sources(objects_LogicalLogNative PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/data/log.cppm")
else()
    target_sources(objects_LogicalLog PRIVATE ${NATIVE_SOURCES})
    add_precompiled_header(objects_LogicalLog ../stdafx.h)
endif()

add_library(${lib_LogicalLog} STATIC $<TARGET_OBJECTS:objects_LogicalLog>)
if(BUILD_SF_NATIVE)
    target_sources(${lib_LogicalLog} PRIVATE $<TARGET_OBJECTS:objects_LogicalLogNative>)
endif()

target_link_libraries(${lib_LogicalLog}
  ${lib_KtlLoggerNode}
  ${lib_Common}
  ${lib_data_utilities}
  ${KtlLoggerUser}
  ${lib_KtlLoggerShimUnify}
  ${KtlLoggerUser}
  ${Ktlfull}
    )

set_target_properties(${lib_LogicalLog} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

