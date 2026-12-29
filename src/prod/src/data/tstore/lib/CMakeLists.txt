set(STORE_SOURCES
    ../ByteAlignedReaderWriterHelper.cpp
    ../CheckpointFile.cpp
    ../ConsolidationTask.cpp
    ../Constants.cpp
    ../CopyManager.cpp
    ../Diagnostics.cpp
    ../FileCountMergeConfiguration.cpp
    ../FileMetadata.cpp
    ../FilePropertySection.cpp
    ../Index.cpp
    ../KBufferComparer.cpp
    ../KeyCheckpointFile.cpp
    ../KeyCheckpointFileProperties.cpp
    ../KeyChunkMetadata.cpp
    ../KeySizeEstimator.cpp
    ../MemoryBuffer.cpp
    ../MetadataManager.cpp
    ../MetadataManagerFileProperties.cpp
    ../MetadataOperationData.cpp
    ../MetadataTable.cpp
    ../MergeHelper.cpp
    ../NullableStringStateSerializer.cpp
    ../PostMergeMetadataTableInformation.cpp
    ../PropertyChunkMetadata.cpp
    ../SharedBinaryReader.cpp
    ../RedoUndoOperationData.cpp
    ../SharedBinaryWriter.cpp
    ../StoreCopyStream.cpp
    ../StoreTraceComponent.cpp
    ../StreamPool.cpp
    ../StringStateSerializer.cpp
    ../ValueCheckpointFile.cpp
    ../ValueCheckpointFileProperties.cpp
    ../KBufferSerializer.cpp
    ../StoreEventSource.cpp
    ../StoreInitializationParameters.cpp
    ../FileMetaDataComparer.cpp
    ../PerformanceCounterWriter.cpp
    ../CheckpointPerformanceCounterWriter.cpp
    ../CopyPerformanceCounterWriter.cpp
)

include_directories("..")

add_library(objects_TStore OBJECT ../StorePerformanceCounters.cpp)

if(BUILD_SF_NATIVE)
    set_target_properties(objects_TStore PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    opensf_storage_objects(objects_TStoreCore ${STORE_SOURCES})
    opensf_storage_policy_objects(objects_TStoreProvider ../StoreStateProviderFactory.cpp)
    target_sources(objects_TStoreCore PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/data/tstore.cppm")
else()
    target_sources(objects_TStore PRIVATE ${STORE_SOURCES} ../StoreStateProviderFactory.cpp)
    add_precompiled_header(objects_TStore ../stdafx.h)
endif()

add_library(${lib_TStore} STATIC $<TARGET_OBJECTS:objects_TStore>)
if(BUILD_SF_NATIVE)
    target_sources(${lib_TStore} PRIVATE
        $<TARGET_OBJECTS:objects_TStoreCore>
        $<TARGET_OBJECTS:objects_TStoreProvider>)
endif()
target_link_libraries(${lib_TStore}
    ${lib_TransactionalReplicator}
    ${Ktlfull}
)

set_target_properties(${lib_TStore} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

