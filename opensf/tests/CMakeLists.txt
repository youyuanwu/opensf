function(add_opensf_test name timeout)
    set(target "OpenSF.${name}.Test")
    add_executable(${target} "common/${name}.Test.cpp")
    target_link_libraries(${target} PRIVATE OpenSFTestModules ${ARGN})
    set_target_properties(${target} PROPERTIES CXX_SCAN_FOR_MODULES ON
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
    set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS ${target})
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES TIMEOUT ${timeout})
endfunction()

foreach(name IN LISTS OPENSF_OS_TESTS)
    add_opensf_test(${name} 15 opensf::os_module)
endforeach()
add_opensf_test(Utf16 15 opensf::utf16)
set_target_properties(OpenSF.Utf16.Test PROPERTIES INCLUDE_DIRECTORIES "" OPENSF_SDK_FREE TRUE)
add_opensf_test(Guid 15 opensf::guid_module)
set_target_properties(OpenSF.Guid.Test PROPERTIES INCLUDE_DIRECTORIES "" OPENSF_SDK_FREE TRUE)
add_opensf_test(Json 15 opensf::json_module)
set_target_properties(OpenSF.Json.Test PROPERTIES
    INCLUDE_DIRECTORIES "" OPENSF_SDK_FREE TRUE OPENSF_EAGER_TEMPLATES ON)
add_opensf_test(KtlFoundation 15 KtlFoundation)
set_target_properties(OpenSF.KtlFoundation.Test PROPERTIES
    INCLUDE_DIRECTORIES "" OPENSF_SDK_FREE TRUE OPENSF_EAGER_TEMPLATES ON)
add_opensf_test(KtlCore 15 ktlcore)
set_target_properties(OpenSF.KtlCore.Test PROPERTIES
    INCLUDE_DIRECTORIES "" OPENSF_SDK_FREE TRUE OPENSF_EAGER_TEMPLATES ON)
add_opensf_test(Certificates 15 opensf::common_certificates_module opensf::tests_certificates_module)
target_sources(OpenSF.Certificates.Test PRIVATE "common/Certificates.${CMAKE_SYSTEM_NAME}.Test.cpp")
set_target_properties(OpenSF.Certificates.Test PROPERTIES
    INCLUDE_DIRECTORIES "" OPENSF_SDK_FREE TRUE OPENSF_EAGER_TEMPLATES ON)
add_opensf_test(Credentials 30 opensf::transport_tls_module opensf::transport_authorization_module
    opensf::tests_certificates_module)
target_sources(OpenSF.Credentials.Test PRIVATE common/Tls.Test.cpp "common/Credentials.${CMAKE_SYSTEM_NAME}.Test.cpp")
set_target_properties(OpenSF.Credentials.Test PROPERTIES
    INCLUDE_DIRECTORIES "" OPENSF_SDK_FREE TRUE OPENSF_EAGER_TEMPLATES ON)
add_opensf_test(Synchronization 30 Threads::Threads)
set_property(TARGET OpenSF.Synchronization.Test PROPERTY OPENSF_SDK_FREE TRUE)
add_opensf_test(Net 15 OpenSFTcpServer opensf::os_module)

add_library(OpenSF.Win32Abi.Test OBJECT common/Win32Abi.Test.cpp)
target_link_libraries(OpenSF.Win32Abi.Test PRIVATE opensf::win32_scalars_module)
set_target_properties(OpenSF.Synchronization.Test OpenSF.Win32Abi.Test PROPERTIES
    CXX_SCAN_FOR_MODULES ON INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/src/prod/src")

add_executable(SerializationRoundTrip serialization/SerializationRoundTrip.cpp)
set_property(TARGET SerializationRoundTrip PROPERTY OPENSF_SDK_FREE TRUE)
set_property(TARGET SerializationRoundTrip PROPERTY INCLUDE_DIRECTORIES
    "$<TARGET_PROPERTY:objects_serialization,INCLUDE_DIRECTORIES>")
target_link_libraries(SerializationRoundTrip PRIVATE ${lib_Serialization} OpenSFTestModules)
set_target_properties(SerializationRoundTrip PROPERTIES
    CXX_SCAN_FOR_MODULES ON OPENSF_EAGER_TEMPLATES ON RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS SerializationRoundTrip)
add_test(NAME SerializationRoundTrip COMMAND SerializationRoundTrip WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")

if(WIN32)
    set_property(TARGET SerializationRoundTrip PROPERTY RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
    return()
endif()

target_sources(Common.Test PRIVATE common/ErrorCodeModule.Test.cpp common/FormattingTypes.Test.cpp
    common/NativeValues.Test.cpp common/JsonWire.Test.cpp common/JsonLegacy.Test.cpp)
target_link_libraries(Common.Test PRIVATE opensf::fabrictypes_module)

# Upstream tests still use the model round-trip helper and the API proxy module.
target_sources(ServiceModel.Test PRIVATE serialization/ModelV2RoundTrip.cpp serialization/QueryTime.Test.cpp
    serialization/ReflectedJson.Test.cpp serialization/NamingJson.Test.cpp serialization/UpgradeJson.Test.cpp
    serialization/HealthAdapters.Test.cpp serialization/HealthEvaluationJson.Test.cpp
    serialization/Secret.Test.cpp serialization/AccessControl.Test.cpp
    serialization/PublicApiList.Test.cpp serialization/DeploymentJson.Test.cpp serialization/GatewayJson.Test.cpp
    serialization/ChaosJson.Test.cpp serialization/ResourceJson.Test.cpp serialization/ModelV2Json.Test.cpp
    serialization/ServiceRequestJson.Test.cpp serialization/PolymorphicJson.Test.cpp)
target_sources(FM.Test PRIVATE failover/NetworkAllocationPool.Test.cpp failover/FaultInjector.Test.cpp)
target_sources(Replication.Test PRIVATE replication/NativeQueueTransport.Test.cpp)
target_sources(Transport.Test PRIVATE transport/ListenSocket.Test.cpp transport/TcpConnect.Test.cpp)
target_sources(TcpServiceCommunication.Test PRIVATE transport/MessageBuffers.Test.cpp)
target_sources(ClusterManager.SingleNode.Test PRIVATE store/NativeSettings.Test.cpp)
target_sources(Federation.Test PRIVATE lease/LeaseEndpoint.Test.cpp)
target_link_libraries(Federation.Test PRIVATE opensf::os_module)
target_sources(tstore.test PRIVATE ktl/StoreConcurrency.Test.cpp ktl/StoreMerge.Test.cpp ktl/BufferOperations.Test.cpp
    ktl/ProviderMetadata.Test.cpp)
target_link_libraries(tstore.test PRIVATE ReliableCollectionRuntimeImpl)
opensf_eager_sources(ktl/BufferOperations.Test.cpp ktl/ProviderMetadata.Test.cpp)
target_sources(txnreplicator.test PRIVATE ktl/MetadataSnapshots.Test.cpp ktl/LogRecords.Test.cpp
    ktl/TransactionCore.Test.cpp)
target_sources(Hosting2.Test PRIVATE hosting/SymbolicLinks.Test.cpp hosting/OperationStatusMap.Test.cpp
    hosting/ProcessDebugParameters.Test.cpp hosting/ContainerMaps.Test.cpp hosting/ContainerApi.Test.cpp
    hosting/OverlayNetworkJson.Test.cpp)
target_link_libraries(Hosting2.Test PRIVATE opensf::json_module)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(Common.Test PRIVATE common/Certificates.Compatibility.Linux.Test.cpp
        common/Directory.Linux.Test.cpp common/IpUtility.Linux.Test.cpp common/XmlStream.Linux.Test.cpp)
    target_link_libraries(Common.Test PRIVATE opensf::common_certificates_module opensf::tests_certificates_module)
    target_link_options(Common.Test PRIVATE "LINKER:--wrap=getifaddrs" "LINKER:--wrap=freeifaddrs")
    set_property(SOURCE common/Certificates.Compatibility.Linux.Test.cpp TARGET_DIRECTORY Common.Test
        APPEND PROPERTY COMPILE_OPTIONS -fno-delayed-template-parsing)
    opensf_eager_sources(common/Directory.Linux.Test.cpp common/XmlStream.Linux.Test.cpp)
    target_sources(Transport.Test PRIVATE transport/Network.Linux.Test.cpp)
    target_link_options(Transport.Test PRIVATE "LINKER:--wrap=getaddrinfo" "LINKER:--wrap=freeaddrinfo")
    target_sources(Lease.Test PRIVATE lease/LeaseWire.Linux.Test.cpp)
    target_link_libraries(Lease.Test PRIVATE opensf::tests_transport_certificates_module)
    set_tests_properties(Lease.Test DIRECTORY "${PROJECT_SOURCE_DIR}/src/Lease/test" PROPERTIES RESOURCE_LOCK FederationTestPorts)
    target_sources(Hosting2.Test PRIVATE hosting/PrincipalQueries.Linux.Test.cpp hosting/LinuxAccounts.Test.cpp)
    target_sources(ClusterManager.SingleNode.Test PRIVATE cluster/ImageBuilderProcesses.Linux.Test.cpp)
endif()
target_sources(Client.Test PRIVATE filestore/NativeRecords.Test.cpp serialization/RepairJson.Test.cpp)
target_link_libraries(Client.Test PRIVATE SfApiModules)

add_opensf_test(Com 60 opensf::com_module FabricUUID opensf::win32_scalars_module)
add_opensf_test(AsyncCom 60 opensf::async_module FabricUUID opensf::win32_scalars_module opensf::win32_errors_module)
add_opensf_test(AsyncContext 30 opensf::async_module opensf::win32_scalars_module)
add_opensf_test(FabricClient 60 opensf::client_module opensf::cli11_module opensf::win32_scalars_module opensf::win32_errors_module)
add_opensf_test(Runtime 60 opensf::runtime_module opensf::win32_scalars_module opensf::win32_errors_module)
target_sources(OpenSF.Runtime.Test PRIVATE common/StatelessFactory.Test.cpp)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_opensf_test(StructuredTrace 15 FabricCommonStatic SystemServices FabricResources)
    target_link_options(OpenSF.StructuredTrace.Test PRIVATE "LINKER:--wrap=TraceWrapperBinaryStructured")
    add_sf_test(OpenSF.ServiceHost.Test CUSTOM_MAIN common/ServiceHost.Linux.Test.cpp
        CONFIG "${PROJECT_SOURCE_DIR}/src/Common/test/Common.Test.exe.cfg")
    target_link_libraries(OpenSF.ServiceHost.Test PRIVATE SfServiceHost)
endif()

add_sf_test(OpenSF.LogicalLog.Test CUSTOM_MAIN ktl/LogicalLog.Test.cpp
    CONFIG "${PROJECT_SOURCE_DIR}/src/Common/test/Common.Test.exe.cfg" RESCAN LogicalLog KtlLoggerNode data.utilities)
set_target_properties(OpenSF.LogicalLog.Test PROPERTIES
    OPENSF_SDK_FREE TRUE OPENSF_EAGER_TEMPLATES ON
    INCLUDE_DIRECTORIES "$<TARGET_PROPERTY:objects_LogicalLogNative,INCLUDE_DIRECTORIES>")
target_include_directories(OpenSF.LogicalLog.Test PRIVATE
    "${PROJECT_SOURCE_DIR}/shared" "${PROJECT_SOURCE_DIR}/shared/serialization/inc")

add_sf_test(OpenSF.CommonPrimitives.Test CUSTOM_MAIN common/CommonPrimitives.Test.cpp
    CONFIG "${PROJECT_SOURCE_DIR}/src/Common/test/Common.Test.exe.cfg")
add_sf_test(OpenSF.DnsWire.Test CUSTOM_MAIN dns/Wire.Test.cpp
    CONFIG "${PROJECT_SOURCE_DIR}/src/Common/test/Common.Test.exe.cfg")
target_link_libraries(OpenSF.DnsWire.Test PRIVATE DnsService)
add_sf_test(OpenSF.DnsUdp.Test CUSTOM_MAIN dns/Udp.Test.cpp
    CONFIG "${PROJECT_SOURCE_DIR}/src/Common/test/Common.Test.exe.cfg")
target_link_libraries(OpenSF.DnsUdp.Test PRIVATE DnsService opensf::asio_module)
set_tests_properties(OpenSF.DnsUdp.Test PROPERTIES TIMEOUT 30)
foreach(name IN ITEMS OpenSsl TextTraceWriter)
    add_sf_test(OpenSF.${name}.Test CUSTOM_MAIN common/${name}.Test.cpp
        CONFIG "${PROJECT_SOURCE_DIR}/src/Common/test/Common.Test.exe.cfg")
endforeach()
add_sf_test(OpenSF.SerializationFields.Test CUSTOM_MAIN serialization/SerializationFields.Test.cpp
    serialization/HeaderFields.cpp
    CONFIG "${PROJECT_SOURCE_DIR}/src/ServiceModel/test/ServiceModel.Test.exe.cfg")
opensf_eager_sources(serialization/SerializationFields.Test.cpp serialization/HeaderFields.cpp)
add_sf_test(OpenSF.ComTransaction.Test CUSTOM_MAIN common/ComTransaction.Test.cpp
    CONFIG "${PROJECT_SOURCE_DIR}/src/client/test/Client.Test.exe.cfg" RESCAN ${SF_CLIENT_ARCHIVES})
target_link_libraries(OpenSF.ComTransaction.Test PRIVATE SfApiModules opensf::common_com_module)
add_sf_test(OpenSF.TcpLoopback.Test CUSTOM_MAIN transport/TcpLoopback.Test.cpp
    CONFIG "${PROJECT_SOURCE_DIR}/src/Transport/test/Transport.Test.exe.cfg")
target_link_libraries(OpenSF.TcpLoopback.Test PRIVATE opensf::tests_transport_certificates_module)
opensf_eager_sources(transport/TcpLoopback.Test.cpp)
add_sf_test(OpenSF.ManagementSubsystem.Test CUSTOM_MAIN cluster/ManagementSubsystem.Test.cpp
    CONFIG "${PROJECT_SOURCE_DIR}/src/Management/ClusterManager/test1/ClusterManager.SingleNode.Test.exe.cfg"
    RESCAN CentralSecretService ResourceManager ${SF_MANAGEMENT_ARCHIVES} ${SF_NAMING_TEST_ARCHIVES})
target_link_libraries(OpenSF.ManagementSubsystem.Test PRIVATE opensf::json_module)

# Compile the test hook with the driver so its private context types stay out of Federation.
target_sources(objects_Lease PRIVATE lease/LeaseTransport.Linux.cpp)
add_sf_test(FederationLoopback.Test CUSTOM_MAIN federation/FederationLoopback.Test.cpp
    "${PROJECT_SOURCE_DIR}/src/Federation/SiteNodeHelper.cpp" CONFIG federation/FederationLoopback.Test.exe.cfg)
target_link_libraries(FederationLoopback.Test PRIVATE Federation Transport opensf::tests_transport_certificates_module)
set_property(TARGET FederationLoopback.Test PROPERTY OPENSF_EAGER_TEMPLATES ON)
set_tests_properties(FederationLoopback.Test PROPERTIES WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/src/Federation/test")

add_sf_test(FabricGateway.Test CUSTOM_MAIN gateway/FabricGateway.Test.cpp
    CONFIG gateway/FabricGateway.Test.exe.cfg RESCAN ${SF_NAMING_TEST_ARCHIVES})
target_link_libraries(FabricGateway.Test PRIVATE opensf::tests_transport_certificates_module opensf::os_module)
set_tests_properties(FabricGateway.Test PROPERTIES WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/src/FabricGateway")

add_sf_test(Testability.Test CUSTOM_MAIN testability/TestabilitySubsystem.Test.cpp
    CONFIG testability/Testability.Test.exe.cfg RESCAN Testability ${SF_QUERY_TEST_ARCHIVES} FailoverCommon)
set_tests_properties(Testability.Test PROPERTIES WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/src/Testability")
set_tests_properties(OpenSF.TcpLoopback.Test OpenSF.ComTransaction.Test
    FederationLoopback.Test FabricGateway.Test Testability.Test
    PROPERTIES RESOURCE_LOCK FederationTestPorts)

add_subdirectory(cluster)
add_subdirectory(onebox)

# CTest names can refer to other targets, e.g. the logger shim libraries.
get_property(test_targets GLOBAL PROPERTY SF_TEST_TARGETS)
get_property(test_programs GLOBAL PROPERTY SF_TEST_PROGRAMS)
get_property(test_files GLOBAL PROPERTY SF_TEST_FILES)

# The onebox runner also needs the host, CLI and deployable samples (not the test/EchoPackage fixture).
list(APPEND test_targets FabricHost sfctl EchoService CounterService OpenSF.OneboxCertificates)
foreach(sample IN ITEMS Echo Counter)
    set(package "${CMAKE_BINARY_DIR}/samples/${sample}Package")
    list(APPEND test_files "${package}/ApplicationManifest.xml" "${package}/${sample}/ServiceManifest.xml")
endforeach()
list(REMOVE_DUPLICATES test_targets)
foreach(target IN LISTS test_targets)
    get_target_property(type ${target} TYPE)
    if(NOT type STREQUAL "EXECUTABLE")
        message(FATAL_ERROR "Expected a test executable in SF_TEST_TARGETS, got ${target} (${type})")
    endif()
    list(APPEND test_programs "$<TARGET_FILE:${target}>")
endforeach()
add_custom_target(package-tests
    COMMAND "${CMAKE_COMMAND}" "-Dprograms=${test_programs}" "-Dfixtures=${test_files}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/PackageTests.cmake"
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
    BYPRODUCTS "${CMAKE_BINARY_DIR}/native-tests.tar.zst"
    COMMENT "Packaging native CTest and onebox programs, shared libraries and fixtures"
    VERBATIM)
