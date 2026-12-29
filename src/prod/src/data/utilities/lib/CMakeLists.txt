set(NATIVE_SOURCES
  ../AsyncLock.cpp
  ../CRC64.cpp
  ../KAsyncEventHelper.cpp
  ../KPath.cpp
  ../LockControlBlock.cpp
  ../LockHashValue.cpp
  ../LockResourceControlBlock.cpp
  ../LongComparer.cpp
  ../MemoryStream.cpp
  ../IntComparer.cpp
  ../KStringComparer.cpp
  ../RandomGenerator.cpp
  ../SharedException.cpp
  ../ULONG32Comparer.cpp
  ../UnsignedLongComparer.cpp
)

set(FORMATTING_SOURCES
  ../BinaryReader.cpp
  ../BinaryWriter.cpp
  ../BlockHandle.cpp
  ../FileFooter.cpp
  ../FileProperties.cpp
  ../LockHashTable.cpp
  ../LockManager.cpp
  ../OperationData.cpp
  ../PartitionedReplicaId.cpp
  ../ReaderWriterAsyncLock.cpp
  ../VarInt.cpp
)

set(INTEROP_SOURCES
  ../ComOperationData.cpp
  ../ComProxyOperationData.cpp
  ../Partition.cpp
  ../StatusConverter.cpp
  ../StorageFile.cpp
)

include_directories("..")

add_library(objects_data_utilities OBJECT ${INTEROP_SOURCES})

if(BUILD_SF_NATIVE)
    set_target_properties(objects_data_utilities PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    add_library(objects_data_utilities_native OBJECT ${NATIVE_SOURCES})
    add_library(objects_data_utilities_formatting OBJECT ${FORMATTING_SOURCES})
    set_target_properties(objects_data_utilities_native PROPERTIES
        OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON)
    set_target_properties(objects_data_utilities_formatting PROPERTIES
        OPENSF_SDK_MODULES_ONLY TRUE CXX_SCAN_FOR_MODULES ON)
    set_property(TARGET objects_data_utilities_native objects_data_utilities_formatting
        PROPERTY INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/opensf/include"
        "${PROJECT_SOURCE_DIR}/src"
        "${PROJECT_SOURCE_DIR}/ktl/src/inc"
        "${PROJECT_SOURCE_DIR}/ktl/src/linuxinc")
    target_sources(objects_data_utilities_native PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/data/status.cppm")
    target_link_libraries(objects_data_utilities PRIVATE objects_data_utilities_native)
    target_link_libraries(objects_data_utilities_formatting PRIVATE SfFormatting)
else()
    target_sources(objects_data_utilities PRIVATE ${NATIVE_SOURCES} ${FORMATTING_SOURCES})
    add_precompiled_header(objects_data_utilities ../stdafx.h)
endif()

add_library(${lib_data_utilities} STATIC $<TARGET_OBJECTS:objects_data_utilities>)
if(BUILD_SF_NATIVE)
    target_sources(${lib_data_utilities} PRIVATE
        $<TARGET_OBJECTS:objects_data_utilities_native>
        $<TARGET_OBJECTS:objects_data_utilities_formatting>)
endif()
target_link_libraries(${lib_data_utilities}
    ${Ktlfull}
    )

set_target_properties(${lib_data_utilities} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

