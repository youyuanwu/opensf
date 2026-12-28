if(BUILD_SF_NATIVE)
    add_library(objects_FabricRuntime OBJECT dllmain.cpp)
    if(WIN32)
        target_sources(objects_FabricRuntime PRIVATE Loader.Windows.cpp)
    endif()
    set_target_properties(objects_FabricRuntime PROPERTIES CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    target_sources(objects_FabricRuntime PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/fabricruntime/settings.cppm")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/fabricruntime/settings.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    target_link_libraries(objects_FabricRuntime PRIVATE Hosting2 ApiWrappers Store ReliableCollectionRuntimeImpl)
    add_library(FabricRuntime STATIC $<TARGET_OBJECTS:objects_FabricRuntime>)
    target_link_libraries(FabricRuntime PUBLIC Hosting2 PRIVATE ApiWrappers Store ReliableCollectionRuntimeImpl)
    set_target_properties(FabricRuntime PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

    add_library(FabricRuntimeShared SHARED $<TARGET_OBJECTS:objects_FabricRuntime>)
    configure_sf_shared_library(FabricRuntimeShared FabricRuntime ReliableCollectionRuntimeImpl
        ReliableConcurrentQueue ${SF_HOSTING_TEST_ARCHIVES})
    return()
endif()

set( LINUX_SOURCES
  ./dllmain.cpp
  ../../../../../ktl/src/src/wc16.c
)

# Build position independent to be included in shared libraries
add_compile_options(-fPIC)

include_directories(".")

add_library(objects_FabricRuntime OBJECT ${LINUX_SOURCES})

#add_precompiled_header(objects_FabricRuntime ./stdafx.h)

add_library(${lib_FabricRuntime} SHARED $<TARGET_OBJECTS:objects_FabricRuntime>)

set_target_properties(${lib_FabricRuntime} PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

set(EXPORTS_FILE ${CMAKE_CURRENT_BINARY_DIR}/${lib_FabricRuntime}.exports)
generate_exports_file(${lib_FabricRuntime} "${CMAKE_CURRENT_SOURCE_DIR}/FabricRuntime.Linux.def" ${EXPORTS_FILE})

set_target_properties(${lib_FabricRuntime} PROPERTIES 
    LINK_FLAGS "-Wl,-Bsymbolic -Wl,--version-script=${EXPORTS_FILE}")

target_link_libraries(
  ${lib_FabricRuntime}
  ${lib_ReliableCollectionRuntimeImpl}
  ${lib_FabricNode}
  ${lib_Communication}
  ${lib_ManagementSubsystem}
  ${lib_UpgradeService}
  ${lib_Client}
  ${lib_ManagementCommon}
  ${lib_ManagementRepairManager}
  ${lib_HealthManager}
  ${lib_ClusterManager}
  ${lib_ImageStore}
  ${lib_EntreeService}
  ${lib_StoreService}
  ${lib_FabricGateway}
  ${lib_Hosting2}
  ${lib_Testability}
  ${lib_FileStoreService}
  ${lib_Store}
  ${lib_ReliableConcurrentQueue}
  ${lib_TestHooks}
  ${lib_KtlLoggerNode}
  ${lib_TStore}
  ${lib_StoreRepairPolicy}
  ${lib_Replication}
  ${lib_TransactionalReplicator}
  ${lib_ApiWrappers}
  ${lib_Failover}
  ${lib_NetworkInventoryManager}
  ${lib_LoadBalancing}
  ${lib_SystemServices}
  ${lib_ServiceGroup}
  ${lib_ImageModel}
  ${lib_Query}
  ${lib_LeaseAgent}
  ${lib_Lease}
  ${lib_Federation}
  ${lib_ClientServerTransport}
  ${lib_Transport}
  ${lib_Client}
  ${lib_Common}
  ${lib_ServiceModel}
  ${lib_Serialization}
  ${lib_FabricCommon}
  ${lib_InternalFabricUUID}
  ${lib_FabricUUID}
  ${lib_FabricResources}
  ${KtlUser}
  ${Cxx}
  ${CxxABI}
  minizip
  z
  rt
  pthread
)

install(TARGETS ${lib_FabricRuntime} DESTINATION ${TEST_OUTPUT_DIR})

