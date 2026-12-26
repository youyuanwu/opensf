include_directories("..")

set(CLIENT_TEST_SOURCES
  ../ComFabricClient.Test.cpp
  ../FabricClientImpl.test.cpp
  ../MockFabricClientImpl.cpp
  ../TestClientFactory.cpp
)

if(BUILD_SF_NATIVE)
    add_sf_test(Client.Test ${CLIENT_TEST_SOURCES}
        RESCAN ${SF_QUERY_TEST_ARCHIVES}
            ImageStore ImageModel FileStoreService SystemServices ManagementCommon)
    add_precompiled_header(Client.Test ../stdafx.h)
    set_source_files_properties(../MockFabricClientImpl.cpp ../TestClientFactory.cpp
        PROPERTIES CXX_SCAN_FOR_MODULES ON SKIP_PRECOMPILE_HEADERS ON)
    set_tests_properties(Client.Test PROPERTIES RESOURCE_LOCK FederationTestPorts)
    return()
endif()

add_compile_options(-rdynamic)
add_definitions(-DBOOST_TEST_ENABLED)
add_definitions(-DNO_INLINE_EVENTDESCCREATE)

add_executable(${exe_Client.Test}
  ../../../test/BoostUnitTest/btest.cpp
  ${CLIENT_TEST_SOURCES})

add_precompiled_header(${exe_Client.Test} ../stdafx.h)

set_target_properties(${exe_Client.Test} PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY ${TEST_OUTPUT_DIR}) 

target_link_libraries(${exe_Client.Test}
  ${lib_Client}
  ${lib_Serialization}
  ${lib_ApiWrappers}
  ${lib_ClientServerTransport}
  ${lib_Transport}
  ${lib_ManagementCommon}
  ${lib_ManagementRepairManager}
  ${lib_ServiceModel}
  ${lib_ImageStore}
  ${lib_FileStoreService}
  ${lib_SystemServices}
  ${lib_Common}
  ${lib_FabricUUID}
  ${lib_FabricCommon}
  ${lib_FabricResources}
  ${lib_InternalFabricUUID}
  ${KtlUser}
  ${BoostTest2}
  ${Cxx}
  ${CxxABI}
  ssh2
  minizip
  z
  m
  rt
  jemalloc
  pthread
  dl
  xml2
  uuid
)

install(
    FILES ./Client.Test.exe.cfg
    DESTINATION ${TEST_OUTPUT_DIR}
	RENAME ${exe_Client.Test}.cfg
)


