set( LINUX_SOURCES
  ../AsyncLock.cpp
  ../BinaryReader.cpp
  ../BinaryWriter.cpp
  ../BlockHandle.cpp
  ../ComOperationData.cpp
  ../ComProxyOperationData.cpp
  ../CRC64.cpp
  ../FileFooter.cpp
  ../FileProperties.cpp
  ../KAsyncEventHelper.cpp
  ../KPath.cpp
  ../LockControlBlock.cpp
  ../LockHashTable.cpp
  ../LockHashValue.cpp
  ../LockManager.cpp
  ../LockModeComparer.cpp
  ../LockResourceControlBlock.cpp
  ../LongComparer.cpp
  ../MemoryStream.cpp
  ../OperationData.cpp
  ../IntComparer.cpp
  ../KStringComparer.cpp
  ../PartitionedReplicaId.cpp
  ../Partition.cpp
  ../PrimeLockRequest.cpp
  ../RandomGenerator.cpp
  ../ReaderWriterAsyncLock.cpp
  ../SharedException.cpp
  ../StatusConverter.cpp
  ../ULONG32Comparer.cpp
  ../UnsignedLongComparer.cpp
  ../VarInt.cpp
)

include_directories("..")

add_library(objects_data_utilities OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_target_properties(objects_data_utilities PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    target_sources(objects_data_utilities PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/data/status.cppm")
else()
    add_precompiled_header(objects_data_utilities ../stdafx.h)
endif()

add_library(${lib_data_utilities} STATIC $<TARGET_OBJECTS:objects_data_utilities>)
target_link_libraries(${lib_data_utilities}
    ${Ktlfull}
    )

set_target_properties(${lib_data_utilities} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

