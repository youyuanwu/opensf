find_package(stdexec 0.11 CONFIG REQUIRED)

function(opensf_module name)
    string(REPLACE "." "/" path "${name}")
    string(REPLACE "." "_" module_name "${name}")
    set(target "opensf_${module_name}_module")
    add_library(${target} STATIC)
    add_library(opensf::${module_name}_module ALIAS ${target})
    target_compile_features(${target} PUBLIC cxx_std_23)
    set_property(TARGET ${target} PROPERTY CXX_COMPILER_LAUNCHER "")
    set_property(TARGET ${target} PROPERTY OPENSF_EAGER_TEMPLATES ON)
    # Match stdexec's workaround for Clang module codegen (llvm/llvm-project#214780).
    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 24 AND NOT name MATCHES "^(com|asio)$")
        target_compile_options(${target} PRIVATE -Wno-builtin-macro-redefined -U__cpp_pack_indexing)
    endif()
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

add_library(OpenSFWorkerPool STATIC threadpool/WorkerPool.cpp)
set_property(TARGET OpenSFWorkerPool PROPERTY CXX_SCAN_FOR_MODULES ON)
set_property(TARGET OpenSFWorkerPool PROPERTY OPENSF_EAGER_TEMPLATES ON)
target_link_libraries(OpenSFWorkerPool PRIVATE opensf::stdexec_module Threads::Threads)

opensf_module(asio asio::asio)
add_library(OpenSFTimerService STATIC threadpool/TimerService.cpp)
set_property(TARGET OpenSFTimerService PROPERTY CXX_SCAN_FOR_MODULES ON)
set_property(TARGET OpenSFTimerService PROPERTY OPENSF_EAGER_TEMPLATES ON)
target_link_libraries(OpenSFTimerService PRIVATE opensf::asio_module Threads::Threads)
set_property(TARGET OpenSFWorkerPool OpenSFTimerService opensf_stdexec_module opensf_asio_module
    PROPERTY INCLUDE_DIRECTORIES "")
add_subdirectory(os)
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
# The legacy network serializer and DDK AVL wrapper require MSVC delayed parsing.
target_compile_definitions(SfComponentModules PRIVATE OPENSF_KTL_NO_LEGACY_NETWORK)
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
opensf_module(net opensf::asio_module opensf::stdexec_module STDEXEC::asioexec Threads::Threads)

add_library(OpenSFTcpServer STATIC samples/TcpServer.cpp)
set_property(TARGET OpenSFTcpServer PROPERTY CXX_COMPILER_LAUNCHER "")
set_property(TARGET OpenSFTcpServer PROPERTY CXX_SCAN_FOR_MODULES ON)
set_source_files_properties(modules/samples/tcpserver.cppm PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
target_sources(OpenSFTcpServer PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/modules"
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/modules/samples/tcpserver.cppm")
target_link_libraries(OpenSFTcpServer PUBLIC opensf::net_module)

add_subdirectory(cli)
add_subdirectory(samples/EchoService)
add_subdirectory(samples/CounterService)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
