include_directories("..")

set(TRANSPORT_TEST_SOURCES
  ../TestCommon.cpp

  # test code
  ../IpcMessaging.test.cpp
  ../Message.Test.cpp
  ../MemoryTransport.Test.cpp
  ../Multicast.Test.cpp
  ../RequestTable.Test.cpp
  ../SecureTransport.Test.cpp
  ../SecuritySettings.test.cpp
  ../TcpDatagramTransport.Test.cpp
  ../TcpTransportUtility.test.cpp
  ../UnreliableTransport.Test.cpp
  )

if(BUILD_SF_NATIVE)
    add_sf_test(Transport.Test ${TRANSPORT_TEST_SOURCES})
    add_precompiled_header(Transport.Test ../stdafx.h)
    set_source_files_properties(../MemoryTransport.Test.cpp ../Multicast.Test.cpp ../RequestTable.Test.cpp
        PROPERTIES CXX_SCAN_FOR_MODULES ON SKIP_PRECOMPILE_HEADERS ON)
    # Avoid wildcard/non-loopback listeners and large queue/connection stress tests.
    set_tests_properties(Transport.Test PROPERTIES TIMEOUT 600 RESOURCE_LOCK FederationTestPorts
        ENVIRONMENT "BOOST_TEST_RUN_FILTERS=!IpcTests/DualListener:!TcpSuite/ListenEndpointTest,SimpleTcpTestWithLocal*,Drain*,IncomingConnectionThrottle*")
    return()
endif()

add_compile_options(-rdynamic)
add_definitions(-DBOOST_TEST_ENABLED)
add_definitions(-DNO_INLINE_EVENTDESCCREATE)

add_executable(${exe_Transport.Test}
  ../../../test/BoostUnitTest/btest.cpp
  ${TRANSPORT_TEST_SOURCES}
)

add_precompiled_header(${exe_Transport.Test} ../stdafx.h)

set_target_properties(${exe_Transport.Test} PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY ${TEST_OUTPUT_DIR}) 

target_link_libraries(${exe_Transport.Test}
  ${lib_Serialization}
  ${lib_Transport}
  ${lib_Common}
  ${lib_ServiceModel} 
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
  ${BoostTest2}
)

install(
    FILES ./Transport.Test.exe.cfg
    DESTINATION ${TEST_OUTPUT_DIR}
    RENAME ${exe_Transport.Test}.cfg
)
