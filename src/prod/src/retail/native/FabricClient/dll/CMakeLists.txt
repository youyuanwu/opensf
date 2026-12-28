if(BUILD_SF_NATIVE)
    add_library(FabricClient SHARED dllmain.cpp)
    set_target_properties(FabricClient PROPERTIES CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    target_sources(FabricClient PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/fabricclient/callbacks.cppm")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/fabricclient/callbacks.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    target_link_libraries(FabricClient PRIVATE SfApiModules)
    configure_sf_shared_library(FabricClient FabricClient ${SF_CLIENT_ARCHIVES})
    return()
endif()

set( LINUX_SOURCES
  ./dllmain.cpp
  ../../../../../ktl/src/src/wc16.c
)

include_directories(".")

add_library(objects_FabricClient OBJECT ${LINUX_SOURCES})

#add_precompiled_header(objects_FabricClient ./stdafx.h)

add_library(${lib_FabricClient} SHARED $<TARGET_OBJECTS:objects_FabricClient>)

set_target_properties(${lib_FabricClient} PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

set(EXPORTS_FILE ${CMAKE_CURRENT_BINARY_DIR}/${lib_FabricClient}.exports)
generate_exports_file(${lib_FabricClient} "${CMAKE_CURRENT_SOURCE_DIR}/FabricClient.Linux.def" ${EXPORTS_FILE})

set_target_properties(${lib_FabricClient} PROPERTIES 
    LINK_FLAGS "-Wl,-Bsymbolic -Wl,--version-script=${EXPORTS_FILE}")

target_link_libraries(
  ${lib_FabricClient}
  ${lib_Client}
  ${lib_ApiWrappers}
  ${lib_ManagementCommon}
  ${lib_ManagementRepairManager}
  ${lib_SystemServices}
  ${lib_ImageStore}
  ${lib_ClientServerTransport}
  ${lib_FileStoreService}
  ${lib_Transport}
  ${lib_Common}
  ${lib_ServiceModel}
  ${lib_Serialization}
  ${lib_InternalFabricUUID}
  ${lib_FabricUUID}
  ${lib_FabricCommon}
  ${lib_FabricResources}
  ${KtlUser}
  ${Cxx}
  ${CxxABI}
  crypto
  rt
  pthread
)

install(TARGETS ${lib_FabricClient} DESTINATION ${TEST_OUTPUT_DIR})

