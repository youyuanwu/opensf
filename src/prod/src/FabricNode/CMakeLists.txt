add_subdirectory(lib)

if(BUILD_SF_NATIVE AND BUILD_TESTING)
    add_sf_test(FabricNode.Test FabricNode.Test.cpp RESCAN ${SF_NODE_ARCHIVES})
    set_tests_properties(FabricNode.Test PROPERTIES RESOURCE_LOCK FederationTestPorts TIMEOUT 120)
endif()

