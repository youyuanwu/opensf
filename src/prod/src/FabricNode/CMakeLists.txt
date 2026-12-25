add_subdirectory(lib)

if(BUILD_SF_NATIVE AND BUILD_TESTING)
    set(node_config "${CMAKE_SOURCE_DIR}/opensf/onebox/templates/Fabric.cfg.in")
    set(replicas 1)
    set(quorum 1)
    configure_file("${node_config}" single.cfg @ONLY)
    set(replicas 3)
    set(quorum 2)
    configure_file("${node_config}" "${CMAKE_BINARY_DIR}/test/FabricNode.Test.cluster.cfg" @ONLY)
    add_sf_test(FabricNode.Test FabricNode.Test.cpp CONFIG "${CMAKE_CURRENT_BINARY_DIR}/single.cfg"
        RESCAN ${SF_NODE_ARCHIVES})
    add_executable(FabricNode.TestHost StatelessTestHost.cpp)
    set(archives ${SF_BASE_ARCHIVES} FabricRuntime ReliableCollectionRuntimeImpl ReliableConcurrentQueue
        ${SF_HOSTING_TEST_ARCHIVES} FabricCommonStatic)
    list(JOIN archives "," group)
    target_link_libraries(FabricNode.TestHost PRIVATE "$<LINK_GROUP:RESCAN,${group}>" FabricResources)
    target_link_options(FabricNode.TestHost PRIVATE "LINKER:--undefined=LttngTraceWrapper")
    set_target_properties(FabricNode.TestHost PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
    set(package "${CMAKE_BINARY_DIR}/test/EchoPackage")
    foreach(manifest IN ITEMS ApplicationManifest.xml Echo/ServiceManifest.xml)
        configure_file("${CMAKE_SOURCE_DIR}/opensf/imagebuilder/test/${manifest}" "${package}/${manifest}" COPYONLY)
    endforeach()
    add_custom_command(TARGET FabricNode.TestHost POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${package}/Echo/Code"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:FabricNode.TestHost>" "${package}/Echo/Code/")
    add_dependencies(FabricNode.Test Fabric FabricNode.TestHost)
    target_compile_definitions(FabricNode.Test PRIVATE SF_NODE_EXE="$<TARGET_FILE:Fabric>"
        SF_HOST_EXE="$<TARGET_FILE:FabricNode.TestHost>" SF_TEST_PACKAGE="${package}")
    set_tests_properties(FabricNode.Test PROPERTIES RESOURCE_LOCK FederationTestPorts TIMEOUT 300
        ENVIRONMENT "BOOST_TEST_RUN_FILTERS=!NamingPrimaryFailover*:!NamingQuorumLoss*:!StatelessServiceHost")
    add_test(NAME FabricNode.Hosting.Test COMMAND FabricNode.Test --run_test=StatelessServiceHost)
    set_tests_properties(FabricNode.Hosting.Test PROPERTIES RESOURCE_LOCK FederationTestPorts TIMEOUT 180)
    add_test(NAME FabricNode.Failover.Test COMMAND FabricNode.Test --run_test=NamingPrimaryFailover*)
    set_tests_properties(FabricNode.Failover.Test PROPERTIES RESOURCE_LOCK FederationTestPorts TIMEOUT 480)
    add_test(NAME FabricNode.Quorum.Test COMMAND FabricNode.Test --run_test=NamingQuorumLoss*)
    set_tests_properties(FabricNode.Quorum.Test PROPERTIES RESOURCE_LOCK FederationTestPorts TIMEOUT 600)
endif()

