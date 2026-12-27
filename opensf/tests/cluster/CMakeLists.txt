set(node_config "${CMAKE_CURRENT_SOURCE_DIR}/../../onebox/templates/Fabric.cfg.in")
set(replicas 1)
set(quorum 1)
configure_file("${node_config}" single.cfg @ONLY)
set(replicas 3)
set(quorum 2)
configure_sf_test_file("${node_config}" "${CMAKE_BINARY_DIR}/test/FabricNode.Test.cluster.cfg" @ONLY)
add_sf_test(FabricNode.Test FabricNode.Test.cpp CONFIG "${CMAKE_CURRENT_BINARY_DIR}/single.cfg"
    RESCAN ${SF_NODE_ARCHIVES})
set_property(TARGET FabricNode.Test PROPERTY CXX_SCAN_FOR_MODULES ON)

add_executable(FabricNode.TestHost ../hosting/StatelessTestHost.cpp)
set_property(TARGET FabricNode.TestHost PROPERTY CXX_SCAN_FOR_MODULES ON)
set(archives ${SF_BASE_ARCHIVES} FabricRuntime ReliableCollectionRuntimeImpl ReliableConcurrentQueue
    ${SF_NAMING_TEST_ARCHIVES} FabricCommonStatic)
list(JOIN archives "," group)
target_link_libraries(FabricNode.TestHost PRIVATE "$<LINK_GROUP:RESCAN,${group}>" FabricResources)
target_link_options(FabricNode.TestHost PRIVATE "LINKER:--undefined=LttngTraceWrapper")
set_target_properties(FabricNode.TestHost PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
set(package "${CMAKE_BINARY_DIR}/test/EchoPackage")
foreach(manifest IN ITEMS ApplicationManifest.xml Echo/ServiceManifest.xml)
    configure_sf_test_file("../hosting/EchoPackage/${manifest}" "${package}/${manifest}" COPYONLY)
endforeach()
add_custom_command(OUTPUT "${package}/Echo/Code/FabricTypeHost"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${package}/Echo/Code"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:FabricTypeHost>" "${package}/Echo/Code/"
    DEPENDS FabricTypeHost VERBATIM)
add_custom_target(EchoPackage DEPENDS "${package}/Echo/Code/FabricTypeHost")
add_dependencies(FabricNode.Test Fabric FabricNode.TestHost EchoPackage)
set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS Fabric FabricNode.TestHost)
set_property(GLOBAL APPEND PROPERTY SF_TEST_PROGRAMS "${package}/Echo/Code/FabricTypeHost")
target_compile_definitions(FabricNode.Test PRIVATE SF_NODE_EXE="$<TARGET_FILE:Fabric>"
    SF_HOST_EXE="$<TARGET_FILE:FabricNode.TestHost>" SF_TEST_PACKAGE="${package}")

add_test(NAME FabricNode.Hosting.Test COMMAND FabricNode.Test --run_test=StatelessServiceHost)
add_test(NAME FabricNode.Failover.Test COMMAND FabricNode.Test --run_test=NamingPrimaryFailover*)
add_test(NAME FabricNode.Quorum.Test COMMAND FabricNode.Test --run_test=NamingQuorumLoss*)
set_tests_properties(FabricNode.Test FabricNode.Hosting.Test FabricNode.Failover.Test FabricNode.Quorum.Test
    PROPERTIES RESOURCE_LOCK FederationTestPorts WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/src/FabricNode")
set_tests_properties(FabricNode.Test PROPERTIES TIMEOUT 300
    ENVIRONMENT "BOOST_TEST_RUN_FILTERS=!NamingPrimaryFailover*:!NamingQuorumLoss*:!StatelessServiceHost")
set_tests_properties(FabricNode.Hosting.Test PROPERTIES TIMEOUT 180)
set_tests_properties(FabricNode.Failover.Test PROPERTIES TIMEOUT 480)
set_tests_properties(FabricNode.Quorum.Test PROPERTIES TIMEOUT 600)
