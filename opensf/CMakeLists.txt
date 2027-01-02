find_package(stdexec 0.11 CONFIG REQUIRED)
find_package(asio CONFIG REQUIRED)
find_package(glaze CONFIG REQUIRED)
find_package(stduuid CONFIG REQUIRED)

function(opensf_module name)
    string(REPLACE "." "/" path "${name}")
    string(REPLACE "." "_" module_name "${name}")
    set(target "opensf_${module_name}_module")
    add_library(${target} STATIC)
    add_library(opensf::${module_name}_module ALIAS ${target})
    target_compile_features(${target} PUBLIC cxx_std_23)
    set_property(TARGET ${target} PROPERTY CXX_COMPILER_LAUNCHER "")
    set_property(TARGET ${target} PROPERTY OPENSF_EAGER_TEMPLATES ON)
    target_sources(${target} PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS modules FILES "modules/${path}.cppm")
    target_link_libraries(${target} PUBLIC ${ARGN})
endfunction()

function(opensf_sdk_module name)
    opensf_module(${name} ${ARGN})
    string(REPLACE "." "_" module_name "${name}")
    target_include_directories(opensf_${module_name}_module PRIVATE "${OPENSF_SDK_DIR}")
endfunction()

opensf_module(stdexec STDEXEC::stdexec)
opensf_module(asio asio::asio)
opensf_module(common.certificates ssc::x509_modules)
target_sources(opensf_common_certificates_module PRIVATE common/CertificateDiscovery.cpp)
if(WIN32)
    target_sources(opensf_common_certificates_module PRIVATE common/windows/CertificateDiscovery.cpp)
else()
    target_sources(opensf_common_certificates_module PRIVATE common/posix/CertificateDiscovery.cpp)
    target_link_libraries(opensf_common_certificates_module PRIVATE opensf::os_module)
endif()
set_target_properties(opensf_common_certificates_module PROPERTIES
    CXX_SCAN_FOR_MODULES ON INCLUDE_DIRECTORIES "")

opensf_module(transport.authorization ssc::tls_modules)
opensf_module(transport.binding ssc::tls_modules)
opensf_module(transport.credentials opensf::common_certificates_module opensf::transport_binding_module)
target_sources(opensf_transport_credentials_module PRIVATE transport/Credentials.cpp)
opensf_module(transport.tls opensf::transport_credentials_module)
target_sources(opensf_transport_tls_module PRIVATE transport/Tls.cpp transport/FrameAdapter.cpp)
if(WIN32)
    set(tls_platform windows)
    set(tls_adapter ssc::tls_schannel_modules)
else()
    set(tls_platform posix)
    set(tls_adapter ssc::tls_openssl_modules)
endif()
target_sources(opensf_transport_binding_module PUBLIC FILE_SET backend TYPE CXX_MODULES
    BASE_DIRS transport FILES transport/${tls_platform}/Binding.cppm)
target_sources(opensf_transport_tls_module PRIVATE FILE_SET backend TYPE CXX_MODULES
    BASE_DIRS transport FILES transport/${tls_platform}/Records.cppm)
target_link_libraries(opensf_transport_binding_module PUBLIC ${tls_adapter})
set_target_properties(opensf_transport_authorization_module opensf_transport_binding_module opensf_transport_credentials_module
    opensf_transport_tls_module PROPERTIES CXX_SCAN_FOR_MODULES ON INCLUDE_DIRECTORIES "")

opensf_module(guid)
set_target_properties(opensf_guid_module PROPERTIES
    CXX_SCAN_FOR_MODULES ON INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(opensf_guid_module PRIVATE stduuid)

opensf_module(json)
set_target_properties(opensf_json_module PROPERTIES
    CXX_SCAN_FOR_MODULES ON INCLUDE_DIRECTORIES "" OPENSF_SDK_FREE TRUE)
target_link_libraries(opensf_json_module PRIVATE glaze::glaze opensf::utf16)

add_library(OpenSFWorkerPool STATIC threadpool/WorkerPool.cpp)
add_library(OpenSFTimerService STATIC threadpool/TimerService.cpp)
set_target_properties(OpenSFWorkerPool OpenSFTimerService PROPERTIES
    CXX_SCAN_FOR_MODULES ON OPENSF_EAGER_TEMPLATES ON INCLUDE_DIRECTORIES "")
set_property(TARGET opensf_stdexec_module opensf_asio_module PROPERTY INCLUDE_DIRECTORIES "")
target_link_libraries(OpenSFWorkerPool PRIVATE opensf::stdexec_module Threads::Threads)
target_link_libraries(OpenSFTimerService PRIVATE opensf::asio_module Threads::Threads)
add_subdirectory(os)

opensf_module(net.tcp opensf::asio_module opensf::os_module Threads::Threads)
set_target_properties(opensf_net_tcp_module PROPERTIES CXX_SCAN_FOR_MODULES ON INCLUDE_DIRECTORIES "")
opensf_module(net opensf::net_tcp_module opensf::stdexec_module STDEXEC::asioexec Threads::Threads)
# Keep the adapter headers separate from imports of the same Asio and stdexec declarations.
target_sources(opensf_net_module PUBLIC FILE_SET CXX_MODULES FILES modules/net/adapters.cppm)
add_library(OpenSFTcpServer STATIC samples/TcpServer.cpp)
set_property(TARGET OpenSFTcpServer PROPERTY CXX_COMPILER_LAUNCHER "")
set_property(TARGET OpenSFTcpServer PROPERTY CXX_SCAN_FOR_MODULES ON)
set_source_files_properties(modules/samples/tcpserver.cppm PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
target_sources(OpenSFTcpServer PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/modules"
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/modules/samples/tcpserver.cppm")
target_link_libraries(OpenSFTcpServer PUBLIC opensf::net_module)

if(BUILD_TESTING)
    opensf_module(tests.certificates OpenSFTestModules ssc::x509_modules)
    set_target_properties(opensf_tests_certificates_module PROPERTIES
        CXX_SCAN_FOR_MODULES ON OPENSF_SDK_FREE TRUE INCLUDE_DIRECTORIES "")
endif()

if(WIN32)
    if(BUILD_TESTING)
        # Only expose the KTL test ABI. The full compatibility SDK shadows the CRT's sal.h.
        set(OPENSF_SDK_DIR "${CMAKE_CURRENT_BINARY_DIR}/ktl-sdk")
        foreach(header IN ITEMS FabricAbi.h HandleValues.h winerror.h)
            configure_file("compat/sdk/${header}" "${OPENSF_SDK_DIR}/${header}" COPYONLY)
        endforeach()
        opensf_sdk_module(win32.scalars)
        opensf_sdk_module(win32.errors)
        target_include_directories(opensf_win32_scalars_module PRIVATE include)
        target_include_directories(opensf_win32_errors_module PRIVATE include)
        add_subdirectory(tests)
    endif()
    return()
endif()
opensf_sdk_module(com)
target_include_directories(opensf_com_module INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
opensf_sdk_module(common.json.interfaces)
opensf_sdk_module(win32types)
opensf_sdk_module(win32.scalars)
opensf_sdk_module(win32.errors)
opensf_sdk_module(win32.records opensf::win32_scalars_module)
opensf_sdk_module(win32.security opensf::win32_scalars_module)
opensf_sdk_module(win32.certificates opensf::win32_scalars_module)
opensf_sdk_module(common.xml.interfaces opensf::win32_scalars_module)
opensf_sdk_module(data.runtime)
include(cmake/FabricTypes.cmake)
include(cmake/FabricIdl.cmake)
opensf_sdk_module(common.com opensf::fabriccommon_module opensf::win32_errors_module opensf::win32_scalars_module)
opensf_module(common.com.config opensf::fabriccommon_internal_module opensf::common_com_module)
opensf_sdk_module(lease.types)
opensf_sdk_module(lease.api opensf::lease_types_module opensf::win32_scalars_module)

add_library(SfComponentModules STATIC)
set_target_properties(SfComponentModules PROPERTIES
    CXX_COMPILER_LAUNCHER "" ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}")
target_sources(SfComponentModules PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/modules"
    FILES modules/common/components.cppm modules/fabricruntime/contracts.cppm
        modules/servicemodel/deployment.cppm modules/node/services.cppm)
set_property(TARGET SfComponentModules PROPERTY OPENSF_EAGER_TEMPLATES ON)
# Import Common's modules without archiving their object files a second time.
add_library(SfFormattingImports INTERFACE)
target_link_libraries(SfFormattingImports INTERFACE SfFormatting)
target_link_libraries(SfComponentModules PUBLIC opensf::common_com_module opensf::lease_types_module
    PRIVATE SfFormattingImports opensf::asio_module opensf::common_json_interfaces_module
        opensf::win32_records_module opensf::win32_security_module opensf::common_com_config_module)
opensf_import_fabric_types(SfComponentModules)

opensf_module(async opensf::com_module opensf::stdexec_module opensf::fabriccommon_module Threads::Threads)
opensf_module(client opensf::async_module opensf::fabricclient_module FabricClient)
opensf_module(runtime opensf::async_module opensf::fabricruntime_module FabricRuntimeShared PkgConfig::ICU_UC)
foreach(target IN ITEMS opensf_async_module opensf_client_module opensf_runtime_module)
    target_link_libraries(${target} PRIVATE opensf::win32_scalars_module opensf::win32_errors_module)
endforeach()

find_package(CLI11 CONFIG REQUIRED)
opensf_module(cli11)
set_target_properties(opensf_cli11_module PROPERTIES
    CXX_SCAN_FOR_MODULES ON OPENSF_SDK_FREE TRUE INCLUDE_DIRECTORIES "")
target_link_libraries(opensf_cli11_module PRIVATE CLI11::CLI11)

add_subdirectory(cli)
add_subdirectory(samples/EchoService)
add_subdirectory(samples/CounterService)

if(BUILD_TESTING)
    opensf_module(tests.transport.certificates opensf::tests_certificates_module ServiceModel)
    add_subdirectory(tests)
endif()
