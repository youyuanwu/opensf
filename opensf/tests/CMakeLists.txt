# Extend the upstream suites without changing their filters, fixtures or PCHs.
target_sources(Common.Test PRIVATE common/OpenSsl.Test.cpp)
target_sources(Transport.Test PRIVATE transport/TcpLoopback.Test.cpp)
target_sources(ClusterManager.SingleNode.Test PRIVATE cluster/ManagementSubsystem.Test.cpp)

add_sf_test(OpenSF.Com.Test common/Com.Test.cpp CONFIG common/OpenSF.Com.Test.exe.cfg RESCAN FabricUUID)
target_link_libraries(OpenSF.Com.Test PRIVATE opensf::com)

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
