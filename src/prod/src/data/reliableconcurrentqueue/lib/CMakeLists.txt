set (lib_ReliableConcurrentQueue "ReliableConcurrentQueue" CACHE STRING "ReliableConcurrentQueue library")

set( LINUX_SOURCES
  ../RCQStateProviderFactory.cpp
)

include_directories("..")

if(BUILD_SF_NATIVE)
    opensf_storage_policy_objects(objects_ReliableConcurrentQueue ${LINUX_SOURCES})
else()
    add_library(objects_ReliableConcurrentQueue OBJECT ${LINUX_SOURCES})
    target_sources(objects_ReliableConcurrentQueue PRIVATE ../stdafx.cpp)
    add_precompiled_header(objects_ReliableConcurrentQueue ../stdafx.h FORCEINCLUDE)
endif()

add_library(${lib_ReliableConcurrentQueue} STATIC $<TARGET_OBJECTS:objects_ReliableConcurrentQueue>)
target_link_libraries(${lib_ReliableConcurrentQueue}
    ${lib_TStore}
    ${lib_TransactionalReplicator}
    ${Ktlfull}
)

set_target_properties(${lib_ReliableConcurrentQueue} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 


