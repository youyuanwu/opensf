# Extend the upstream suites without changing their filters, fixtures or PCHs.
target_sources(Common.Test PRIVATE common/OpenSsl.Test.cpp common/CommonPrimitives.Test.cpp common/TextTraceWriter.Test.cpp)
set_source_files_properties(common/OpenSsl.Test.cpp common/TextTraceWriter.Test.cpp
    TARGET_DIRECTORY Common.Test PROPERTIES CXX_SCAN_FOR_MODULES ON)
target_sources(ServiceModel.Test PRIVATE
    serialization/ModelV2RoundTrip.cpp
    serialization/SerializationFields.Test.cpp)
target_sources(Client.Test PRIVATE common/ComTransaction.Test.cpp)
target_link_libraries(Client.Test PRIVATE SfApiModules)
target_sources(Transport.Test PRIVATE transport/TcpLoopback.Test.cpp)
target_sources(ClusterManager.SingleNode.Test PRIVATE cluster/ManagementSubsystem.Test.cpp)

find_package(ut 2.3.1 CONFIG REQUIRED)
find_package(CLI11 CONFIG REQUIRED)

add_executable(OpenSF.Synchronization.Test common/Synchronization.Test.cpp)
target_link_libraries(OpenSF.Synchronization.Test PRIVATE Pal Boost::ut Threads::Threads)
set_target_properties(OpenSF.Synchronization.Test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
add_test(NAME OpenSF.Synchronization.Test COMMAND OpenSF.Synchronization.Test)
set_tests_properties(OpenSF.Synchronization.Test PROPERTIES TIMEOUT 30)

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

add_executable(OpenSF.AsyncContext.Test common/AsyncContext.Test.cpp)
target_link_libraries(OpenSF.AsyncContext.Test PRIVATE opensf::async Boost::ut)
set_target_properties(OpenSF.AsyncContext.Test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
add_test(NAME OpenSF.AsyncContext.Test COMMAND OpenSF.AsyncContext.Test)
set_tests_properties(OpenSF.AsyncContext.Test PROPERTIES TIMEOUT 30)

add_executable(OpenSF.FabricClient.Test common/FabricClient.Test.cpp)
target_link_libraries(OpenSF.FabricClient.Test PRIVATE opensf::client Boost::ut CLI11::CLI11)
set_target_properties(OpenSF.FabricClient.Test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
add_test(NAME OpenSF.FabricClient.Test COMMAND OpenSF.FabricClient.Test)
set_tests_properties(OpenSF.FabricClient.Test PROPERTIES TIMEOUT 60)

add_executable(OpenSF.Runtime.Test common/Runtime.Test.cpp)
target_link_libraries(OpenSF.Runtime.Test PRIVATE opensf::runtime Boost::ut)
set_target_properties(OpenSF.Runtime.Test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
add_test(NAME OpenSF.Runtime.Test COMMAND OpenSF.Runtime.Test)
set_tests_properties(OpenSF.Runtime.Test PROPERTIES TIMEOUT 60)

add_executable(OpenSF.Net.Test common/Net.Test.cpp)
target_link_libraries(OpenSF.Net.Test PRIVATE opensf::net Boost::ut)
set_target_properties(OpenSF.Net.Test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
add_test(NAME OpenSF.Net.Test COMMAND OpenSF.Net.Test)
set_tests_properties(OpenSF.Net.Test PROPERTIES TIMEOUT 15)

add_executable(SerializationRoundTrip serialization/SerializationRoundTrip.cpp)
target_compile_definitions(SerializationRoundTrip PRIVATE KTL_CORE_LIB)
target_link_libraries(SerializationRoundTrip PRIVATE ${lib_Serialization})
set_target_properties(SerializationRoundTrip PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
add_test(NAME SerializationRoundTrip COMMAND SerializationRoundTrip WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")

add_sf_test(FederationLoopback.Test federation/FederationLoopback.Test.cpp
    "${PROJECT_SOURCE_DIR}/src/Federation/SiteNodeHelper.cpp" CONFIG federation/FederationLoopback.Test.exe.cfg)
target_link_libraries(FederationLoopback.Test PRIVATE Federation Transport)
set_property(TARGET FederationLoopback.Test PROPERTY CXX_SCAN_FOR_MODULES ON)
set_tests_properties(FederationLoopback.Test PROPERTIES WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/src/Federation/test")

add_sf_test(FabricGateway.Test gateway/FabricGateway.Test.cpp
    CONFIG gateway/FabricGateway.Test.exe.cfg RESCAN ${SF_NAMING_TEST_ARCHIVES})
set_property(TARGET FabricGateway.Test PROPERTY CXX_SCAN_FOR_MODULES ON)
set_tests_properties(FabricGateway.Test PROPERTIES WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/src/FabricGateway")

add_sf_test(Testability.Test testability/TestabilitySubsystem.Test.cpp
    CONFIG testability/Testability.Test.exe.cfg RESCAN Testability ${SF_QUERY_TEST_ARCHIVES} FailoverCommon)
set_property(TARGET Testability.Test PROPERTY CXX_SCAN_FOR_MODULES ON)
set_tests_properties(Testability.Test PROPERTIES WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/src/Testability")
set_tests_properties(FederationLoopback.Test FabricGateway.Test Testability.Test
    PROPERTIES RESOURCE_LOCK FederationTestPorts)

add_subdirectory(cluster)

# Tests in this directory use their executable target names as CTest names.
get_property(local_tests DIRECTORY PROPERTY TESTS)
get_property(test_targets GLOBAL PROPERTY SF_TEST_TARGETS)
list(APPEND test_targets ${local_tests})
list(REMOVE_DUPLICATES test_targets)
get_property(test_programs GLOBAL PROPERTY SF_TEST_PROGRAMS)
get_property(test_files GLOBAL PROPERTY SF_TEST_FILES)
foreach(target IN LISTS test_targets)
    list(APPEND test_programs "$<TARGET_FILE:${target}>")
endforeach()
add_custom_target(package-tests
    COMMAND "${CMAKE_COMMAND}" "-Dprograms=${test_programs}" "-Dfixtures=${test_files}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/PackageTests.cmake"
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
    BYPRODUCTS "${CMAKE_BINARY_DIR}/native-tests.tar.zst"
    COMMENT "Packaging native CTest programs, shared libraries and fixtures"
    VERBATIM)
