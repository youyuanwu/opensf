add_subdirectory(lib)

if(BUILD_SF_NATIVE AND BUILD_TESTING)
    add_sf_test(FabricNode.Test FabricNode.Test.cpp RESCAN ${SF_NODE_ARCHIVES})
    add_dependencies(FabricNode.Test Fabric)
    target_compile_definitions(FabricNode.Test PRIVATE SF_NODE_EXE="$<TARGET_FILE:Fabric>")
    set_tests_properties(FabricNode.Test PROPERTIES RESOURCE_LOCK FederationTestPorts TIMEOUT 300)
endif()

