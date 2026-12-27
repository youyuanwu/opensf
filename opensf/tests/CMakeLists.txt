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

# vcpkg installs the module source but exports only a header target.
get_target_property(ut_includes Boost::ut INTERFACE_INCLUDE_DIRECTORIES)
find_file(ut_module boost/ut.cppm PATHS ${ut_includes} NO_DEFAULT_PATH REQUIRED)
add_library(OpenSFTestModules STATIC)
set_property(TARGET OpenSFTestModules PROPERTY CXX_COMPILER_LAUNCHER "")
target_compile_options(OpenSFTestModules PRIVATE -fno-delayed-template-parsing)
target_sources(OpenSFTestModules PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS ${ut_includes} FILES "${ut_module}")
target_link_libraries(OpenSFTestModules PUBLIC SfStd)

function(add_opensf_test name timeout)
    set(target "OpenSF.${name}.Test")
    add_executable(${target} "common/${name}.Test.cpp")
    target_link_libraries(${target} PRIVATE OpenSFTestModules ${ARGN})
    set_target_properties(${target} PROPERTIES CXX_SCAN_FOR_MODULES ON
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES TIMEOUT ${timeout})
endfunction()

add_opensf_test(Synchronization 30 Pal Threads::Threads)
add_opensf_test(Com 60 opensf::com FabricUUID)
add_opensf_test(AsyncCom 60 opensf::async FabricUUID)
add_opensf_test(AsyncContext 30 opensf::async)
add_opensf_test(FabricClient 60 opensf::client CLI11::CLI11)
add_opensf_test(Runtime 60 opensf::runtime)
add_opensf_test(Net 15 OpenSFTcpServer)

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
