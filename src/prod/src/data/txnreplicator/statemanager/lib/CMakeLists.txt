set(NATIVE_SOURCES
  ../FactoryArguments.cpp
  ../NamedOperationContext.cpp
)

set(METADATA_SOURCES
  ../ActiveStateProviderEnumerator.cpp
  ../ApplyType.cpp
  ../CheckpointFileAsyncEnumerator.cpp
  ../CheckpointFileBlocks.cpp
  ../CheckpointFileProperties.cpp
  ../Comparer.cpp
  ../CopyNamedOperationData.cpp
  ../CopyOperationDataStream.cpp
  ../Metadata.cpp
  ../MetadataMode.cpp
  ../MetadataOperationData.cpp
  ../NamedOperationData.cpp
  ../NamedOperationDataStream.cpp
  ../OperationDataEnumerator.cpp
  ../OpenParameters.cpp
  ../RedoOperationData.cpp
  ../SerializableMetadata.cpp
  ../SerializableMetadataEnumerator.cpp
  ../SerializationMode.cpp
  ../StateProviderInfoInternal.cpp
)

set(DISPATCH_SOURCES
  ../ApiDispatcher.cpp
  ../CheckpointFile.cpp
  ../CheckpointManager.cpp
  ../Helper.cpp
  ../MetadataManager.cpp
  ../StateManagerEventSource.cpp
  ../StateManagerLockContext.cpp
  ../StateManagerTransactionContext.cpp
)

set(MANAGER_SOURCES
  ../StateManager.cpp
  ../StateManagerFactory.cpp
)

include_directories("..")

if(BUILD_SF_NATIVE)
    opensf_storage_policy_objects(objects_statemanager ${MANAGER_SOURCES})
    add_library(objects_statemanager_native OBJECT ${NATIVE_SOURCES})
    add_library(objects_statemanager_metadata OBJECT ${METADATA_SOURCES})
    opensf_storage_objects(objects_statemanager_dispatch ${DISPATCH_SOURCES})
    set_target_properties(objects_statemanager_native PROPERTIES
        OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON)
    set_target_properties(objects_statemanager_metadata PROPERTIES
        OPENSF_SDK_MODULES_ONLY TRUE CXX_SCAN_FOR_MODULES ON)
    set_property(TARGET objects_statemanager_native objects_statemanager_metadata
        PROPERTY INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/opensf/include"
        "${PROJECT_SOURCE_DIR}/src"
        "${PROJECT_SOURCE_DIR}/ktl/src/inc"
        "${PROJECT_SOURCE_DIR}/ktl/src/linuxinc")
    target_link_libraries(objects_statemanager_metadata PRIVATE SfFormatting)
else()
    add_library(objects_statemanager OBJECT ${MANAGER_SOURCES} ${NATIVE_SOURCES} ${METADATA_SOURCES} ${DISPATCH_SOURCES})
endif()

add_library(${lib_statemanager} STATIC $<TARGET_OBJECTS:objects_statemanager>)
if(BUILD_SF_NATIVE)
    target_sources(${lib_statemanager} PRIVATE
        $<TARGET_OBJECTS:objects_statemanager_native>
        $<TARGET_OBJECTS:objects_statemanager_dispatch>
        $<TARGET_OBJECTS:objects_statemanager_metadata>)
endif()
target_link_libraries(${lib_statemanager}
    ${lib_txnreplicator_common}
    ${Ktlfull}
    )

set_target_properties(${lib_statemanager} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

