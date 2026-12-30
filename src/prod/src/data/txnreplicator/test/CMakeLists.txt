include_directories("..")
include_directories("../../../ktllogger/sys/ktlshim")
include_directories("../../../ktllogger/sys/inc")

set(TXNREPLICATOR_TEST_SOURCES
  ../ComTransactionalReplicator.Test.cpp
  ../TestStateProvider.Test.cpp
  ../TransactionalReplicatorSettings.Test.cpp
  ../TransactionalReplicator.Test.cpp
  ../IOMonitor.Test.cpp
)

if(BUILD_SF_NATIVE)
    add_sf_test(txnreplicator.test ${TXNREPLICATOR_TEST_SOURCES})
    set_target_properties(txnreplicator.test PROPERTIES
        CXX_COMPILER_LAUNCHER "")
    target_link_libraries(txnreplicator.test PRIVATE txnreplicator.testcommon SfStorageContracts)
    target_compile_definitions(txnreplicator.test PRIVATE OPENSF_IMPORT_STORAGE_OPERATIONS)
    set_tests_properties(txnreplicator.test PROPERTIES TIMEOUT 300 RESOURCE_LOCK FederationTestPorts)
    return()
endif()

add_compile_options(-rdynamic)
add_definitions(-DBOOST_TEST_ENABLED)
add_definitions(-DNO_INLINE_EVENTDESCCREATE)
add_executable(${exe_txnreplicator_test}
  ${PROJECT_SOURCE_DIR}/test/BoostUnitTest/btest.cpp
  ${TXNREPLICATOR_TEST_SOURCES})

add_precompiled_header(${exe_txnreplicator_test} ../stdafx.h)

set_target_properties(${exe_txnreplicator_test} PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY ${TEST_OUTPUT_DIR}
    LINK_FLAGS "-Wl,--allow-multiple-definition") 

target_link_libraries(${exe_txnreplicator_test}
  ${lib_TransactionalReplicator}
  ${lib_data_testcommon}
  ${lib_Replication}
  ${lib_Hosting2}
  ${lib_ServiceModel}
  ${lib_Serialization}
  ${lib_Transport}
  ${lib_Common}
  ${lib_ApiWrappers}
  ${lib_txnreplicator_testcommon}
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
  pthread
  c
  dl
  xml2
  uuid
)

install(
    FILES ./txnreplicator.test.exe.cfg
    DESTINATION ${TEST_OUTPUT_DIR}
    RENAME ${exe_txnreplicator_test}.cfg
)
