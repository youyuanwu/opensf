add_subdirectory(lib)

if(BUILD_SF_NATIVE AND BUILD_TESTING)
    add_sf_test(FabricGateway.Test FabricGateway.Test.cpp RESCAN ${SF_NAMING_TEST_ARCHIVES})
    set_tests_properties(FabricGateway.Test PROPERTIES RESOURCE_LOCK FederationTestPorts)
endif()
