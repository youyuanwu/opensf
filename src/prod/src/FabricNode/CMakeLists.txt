add_subdirectory(lib)

if(BUILD_SF_NATIVE AND BUILD_TESTING)
    set(replicas 1)
    set(quorum 1)
    configure_file(FabricNode.Test.exe.cfg.in single.cfg @ONLY)
    set(replicas 3)
    set(quorum 2)
    configure_file(FabricNode.Test.exe.cfg.in "${CMAKE_BINARY_DIR}/test/FabricNode.Test.cluster.cfg" @ONLY)
    add_sf_test(FabricNode.Test FabricNode.Test.cpp CONFIG "${CMAKE_CURRENT_BINARY_DIR}/single.cfg"
        RESCAN ${SF_NODE_ARCHIVES})
    add_dependencies(FabricNode.Test Fabric)
    target_compile_definitions(FabricNode.Test PRIVATE SF_NODE_EXE="$<TARGET_FILE:Fabric>")
    set_tests_properties(FabricNode.Test PROPERTIES RESOURCE_LOCK FederationTestPorts TIMEOUT 300
        ENVIRONMENT "BOOST_TEST_RUN_FILTERS=!NamingPrimaryFailover*:!NamingQuorumLoss*")
    add_test(NAME FabricNode.Failover.Test COMMAND FabricNode.Test --run_test=NamingPrimaryFailover*)
    set_tests_properties(FabricNode.Failover.Test PROPERTIES RESOURCE_LOCK FederationTestPorts TIMEOUT 480)
    add_test(NAME FabricNode.Quorum.Test COMMAND FabricNode.Test --run_test=NamingQuorumLoss*)
    set_tests_properties(FabricNode.Quorum.Test PROPERTIES RESOURCE_LOCK FederationTestPorts TIMEOUT 600)
endif()

