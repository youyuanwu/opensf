include_directories("..")

set(TCP_SERVICE_COMMUNICATION_TEST_SOURCES
  ../tcpserviceommunication.test.cpp
  ../comfabricservicecommunication.test.cpp
  ../dummyservice.cpp
  ../comdummyservice.cpp
  ../comfabrictransport.test.cpp
  ../ComFabricTransportDummyHandler.cpp
  ../ComFabricTransportDummyCallbackHandler.cpp
)

if(BUILD_SF_NATIVE)
    add_sf_test(TcpServiceCommunication.Test ${TCP_SERVICE_COMMUNICATION_TEST_SOURCES}
        RESCAN TcpServiceCommunication ApiWrappers ApiDefinitions)
    set_property(TARGET TcpServiceCommunication.Test PROPERTY CXX_SCAN_FOR_MODULES ON)
    set_source_files_properties(../ComFabricTransportDummyCallbackHandler.cpp PROPERTIES CXX_SCAN_FOR_MODULES OFF)
    set_tests_properties(TcpServiceCommunication.Test PROPERTIES RESOURCE_LOCK FederationTestPorts)
    return()
endif()

add_compile_options(-rdynamic)
add_definitions(-DBOOST_TEST_ENABLED)
add_definitions(-DNO_INLINE_EVENTDESCCREATE)

add_executable(${exe_TcpServiceCommunication.Test}
  ../../../../test/BoostUnitTest/btest.cpp
  ${TCP_SERVICE_COMMUNICATION_TEST_SOURCES}
)

add_precompiled_header(${exe_TcpServiceCommunication.Test} ../stdafx.h) 

set_target_properties(${exe_TcpServiceCommunication.Test} PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY ${TEST_OUTPUT_DIR}) 

target_link_libraries(${exe_TcpServiceCommunication.Test}
  ${lib_TcpServiceCommunication}
  ${lib_ApiWrappers}
  ${lib_Transport}
  ${lib_AadWrapperServer}
  ${lib_ServiceModel}
  ${lib_Common}
  ${lib_Serialization}
  ${BoostTest2}
  ${Cxx}
  ${CxxABI}
  ${lib_FabricCommon}
  ${lib_FabricResources}
  ssh2
  ssl
  crypto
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
    FILES ./TcpServiceCommunication.Test.exe.cfg
    DESTINATION ${TEST_OUTPUT_DIR}
)
