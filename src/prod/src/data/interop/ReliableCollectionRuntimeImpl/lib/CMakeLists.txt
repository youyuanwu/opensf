set( LINUX_SOURCES
    ../BackupCallbackHandler.cpp
    ../ConfigurationPackageChangeHandler.cpp
    ../DictionaryChangeHandler.cpp
    ../StateManagerChangeHandler.cpp
    ../ComStateProviderFactory.cpp
    ../CancellationTokenSourceCExports.cpp
    ../Helper.cpp
    ../StateProviderCExports.cpp
    ../StateProviderInfoInterop.cpp
    ../StoreKeyEnumeratorCExports.cpp
    ../StoreKeyValueEnumeratorCExports.cpp
    ../TestSettingsCExports.cpp
    ../TransactionCExports.cpp
    ../TStoreCExports.cpp
    ../ReliableConcurrentQueueCExports.cpp
    ../TransactionalReplicatorCExports.cpp
    ../StateProviderEnumeratorCExports.cpp
    ../ReliableCollectionRuntimeImpl.cpp
    ../ReliableCollectionRuntimeMock.cpp
    ../TransactionChangeHandler.cpp
)

include_directories("..")

set(PROVIDER_SOURCES ../CompatRDStateProvider.cpp ../StateProviderFactory.cpp)
set(METADATA_SOURCES ../StateProviderInfo.cpp ../RCREventSource.cpp)

add_library(objects_ReliableCollectionRuntimeImpl OBJECT ${LINUX_SOURCES})

if(NOT BUILD_SF_NATIVE)
    target_sources(objects_ReliableCollectionRuntimeImpl PRIVATE ../stdafx.cpp ${PROVIDER_SOURCES} ${METADATA_SOURCES})
endif()

if(BUILD_SF_NATIVE)
    opensf_storage_objects(objects_ReliableCollectionMetadata ${METADATA_SOURCES})
    opensf_storage_policy_objects(objects_ReliableCollectionProviders ${PROVIDER_SOURCES})
    set_target_properties(objects_ReliableCollectionRuntimeImpl PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
else()
    add_precompiled_header(objects_ReliableCollectionRuntimeImpl ../stdafx.h)
endif()

add_library(${lib_ReliableCollectionRuntimeImpl} STATIC $<TARGET_OBJECTS:objects_ReliableCollectionRuntimeImpl>)
if(BUILD_SF_NATIVE)
    target_sources(${lib_ReliableCollectionRuntimeImpl} PRIVATE
        $<TARGET_OBJECTS:objects_ReliableCollectionMetadata>
        $<TARGET_OBJECTS:objects_ReliableCollectionProviders>)
endif()

target_link_libraries(${lib_ReliableCollectionRuntimeImpl}
    ${lib_ReliableConcurrentQueue}
    ${lib_TStore}
    ${lib_TransactionalReplicator}
    ${Ktlfull}
)

if(BUILD_SF_NATIVE)
    set_target_properties(${lib_ReliableCollectionRuntimeImpl} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
else()
    set_target_properties(${lib_ReliableCollectionRuntimeImpl} PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
endif()

