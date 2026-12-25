# Extend the upstream suites without changing their filters, fixtures or PCHs.
target_sources(Common.Test PRIVATE common/OpenSsl.Test.cpp)
target_sources(Transport.Test PRIVATE transport/TcpLoopback.Test.cpp)
target_sources(ClusterManager.SingleNode.Test PRIVATE cluster/ManagementSubsystem.Test.cpp)

include(FetchContent)
FetchContent_Declare(ut
    URL https://codeload.github.com/boost-ext/ut/tar.gz/refs/tags/v2.3.1
    URL_HASH SHA512=f95bdc9ba483f309bdcbe57d2fef92a0b4301bdb1c83700e711ac152c72a76b1d502a16462cca48074db024c0eb97920ffca7b3236f04c3bb40080c672c80f50
    FIND_PACKAGE_ARGS 2.3.1 CONFIG)
FetchContent_MakeAvailable(ut)

add_executable(OpenSF.Com.Test common/Com.Test.cpp)
target_link_libraries(OpenSF.Com.Test PRIVATE opensf::com Boost::ut FabricUUID)
set_target_properties(OpenSF.Com.Test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
add_test(NAME OpenSF.Com.Test COMMAND OpenSF.Com.Test)
set_tests_properties(OpenSF.Com.Test PROPERTIES TIMEOUT 60)

add_executable(OpenSF.AsyncCom.Test common/AsyncCom.Test.cpp)
target_link_libraries(OpenSF.AsyncCom.Test PRIVATE opensf::async Boost::ut FabricUUID)
set_target_properties(OpenSF.AsyncCom.Test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
add_test(NAME OpenSF.AsyncCom.Test COMMAND OpenSF.AsyncCom.Test)
set_tests_properties(OpenSF.AsyncCom.Test PROPERTIES TIMEOUT 60)

add_executable(OpenSF.FabricClient.Test common/FabricClient.Test.cpp)
target_link_libraries(OpenSF.FabricClient.Test PRIVATE opensf::client Boost::ut)
set_target_properties(OpenSF.FabricClient.Test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
add_test(NAME OpenSF.FabricClient.Test COMMAND OpenSF.FabricClient.Test)
set_tests_properties(OpenSF.FabricClient.Test PROPERTIES TIMEOUT 60)

add_executable(SerializationRoundTrip serialization/SerializationRoundTrip.cpp)
target_compile_definitions(SerializationRoundTrip PRIVATE KTL_CORE_LIB)
target_link_libraries(SerializationRoundTrip PRIVATE ${lib_Serialization})
set_target_properties(SerializationRoundTrip PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
add_test(NAME SerializationRoundTrip COMMAND SerializationRoundTrip WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")

add_sf_test(FederationLoopback.Test federation/FederationLoopback.Test.cpp
    "${PROJECT_SOURCE_DIR}/src/Federation/SiteNodeHelper.cpp" CONFIG federation/FederationLoopback.Test.exe.cfg)
target_link_libraries(FederationLoopback.Test PRIVATE Federation)
target_precompile_headers(FederationLoopback.Test REUSE_FROM Federation.Test)
set_tests_properties(FederationLoopback.Test PROPERTIES WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/src/Federation/test")

add_sf_test(FabricGateway.Test gateway/FabricGateway.Test.cpp
    CONFIG gateway/FabricGateway.Test.exe.cfg RESCAN ${SF_NAMING_TEST_ARCHIVES})
set_tests_properties(FabricGateway.Test PROPERTIES WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/src/FabricGateway")

add_sf_test(Testability.Test testability/TestabilitySubsystem.Test.cpp
    CONFIG testability/Testability.Test.exe.cfg RESCAN Testability ${SF_QUERY_TEST_ARCHIVES} FailoverCommon)
set_tests_properties(Testability.Test PROPERTIES WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/src/Testability")
set_tests_properties(FederationLoopback.Test FabricGateway.Test Testability.Test
    PROPERTIES RESOURCE_LOCK FederationTestPorts)

add_subdirectory(cluster)
