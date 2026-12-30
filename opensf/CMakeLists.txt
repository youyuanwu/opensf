add_library(opensf_com INTERFACE)
add_library(opensf::com ALIAS opensf_com)
target_compile_features(opensf_com INTERFACE cxx_std_20)
target_include_directories(opensf_com INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/compat/sdk")

find_package(stdexec 0.11 CONFIG REQUIRED)

add_library(opensf_async INTERFACE)
add_library(opensf::async ALIAS opensf_async)
target_include_directories(opensf_async INTERFACE "${PROJECT_SOURCE_DIR}/src/prebuilt/sdk")
target_link_libraries(opensf_async INTERFACE opensf::com STDEXEC::stdexec Threads::Threads)

add_library(opensf_net INTERFACE)
add_library(opensf::net ALIAS opensf_net)
target_link_libraries(opensf_net INTERFACE opensf::async STDEXEC::asioexec)

add_library(opensf_client INTERFACE)
add_library(opensf::client ALIAS opensf_client)
target_link_libraries(opensf_client INTERFACE opensf::async FabricClient)

add_library(opensf_runtime INTERFACE)
add_library(opensf::runtime ALIAS opensf_runtime)
target_include_directories(opensf_runtime INTERFACE "${PROJECT_SOURCE_DIR}/src/prebuilt/internal")
target_link_libraries(opensf_runtime INTERFACE opensf::async FabricRuntimeShared PkgConfig::ICU_UC)

function(opensf_sdk_module name)
    cmake_parse_arguments(SDK "GENERATED" "" "" ${ARGN})
    if(SDK_GENERATED)
        set(root "${CMAKE_CURRENT_BINARY_DIR}/modules")
    else()
        set(root "${CMAKE_CURRENT_SOURCE_DIR}/modules")
    endif()
    string(REPLACE "." "/" path "${name}")
    string(REPLACE "." "_" module_name "${name}")
    set(target "opensf_${module_name}_module")
    add_library(${target} STATIC)
    add_library(opensf::${module_name}_module ALIAS ${target})
    target_compile_features(${target} PUBLIC cxx_std_23)
    set_property(TARGET ${target} PROPERTY CXX_COMPILER_LAUNCHER "")
    target_compile_options(${target} PRIVATE -fno-delayed-template-parsing)
    # Match stdexec's workaround for Clang module codegen (llvm/llvm-project#214780).
    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 24 AND NOT name MATCHES "^(com|asio)$")
        target_compile_options(${target} PRIVATE -Wno-builtin-macro-redefined -U__cpp_pack_indexing)
    endif()
    target_sources(${target} PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${root}" FILES "${root}/${path}.cppm")
    target_link_libraries(${target} PUBLIC ${SDK_UNPARSED_ARGUMENTS})
endfunction()

opensf_sdk_module(stdexec STDEXEC::stdexec)

add_library(OpenSFWorkerPool STATIC threadpool/WorkerPool.cpp)
set_property(TARGET OpenSFWorkerPool PROPERTY CXX_SCAN_FOR_MODULES ON)
target_compile_options(OpenSFWorkerPool PRIVATE -fno-delayed-template-parsing)
target_link_libraries(OpenSFWorkerPool PRIVATE opensf::stdexec_module Threads::Threads)

opensf_sdk_module(asio asio::asio)
add_library(OpenSFTimerService STATIC threadpool/TimerService.cpp)
set_property(TARGET OpenSFTimerService PROPERTY CXX_SCAN_FOR_MODULES ON)
target_compile_options(OpenSFTimerService PRIVATE -fno-delayed-template-parsing)
target_link_libraries(OpenSFTimerService PRIVATE opensf::asio_module Threads::Threads)
add_subdirectory(os)
opensf_sdk_module(com opensf::com)
opensf_sdk_module(common.json.interfaces)
opensf_sdk_module(win32types)
include(cmake/FabricTypes.cmake)
opensf_sdk_module(fabrictypes)
opensf_export_fabric_types(opensf_fabrictypes_module "${PROJECT_SOURCE_DIR}/src/prebuilt/sdk/FabricTypes.h")
opensf_sdk_module(fabrictypes.internal opensf::fabrictypes_module)
opensf_export_fabric_types(opensf_fabrictypes_internal_module "${PROJECT_SOURCE_DIR}/src/prebuilt/internal/FabricTypes_.h")
include(cmake/FabricIdl.cmake)
opensf_prepare_sdk_imports()

add_library(SfComponentModules STATIC)
set_target_properties(SfComponentModules PROPERTIES
    CXX_COMPILER_LAUNCHER "" ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}")
target_sources(SfComponentModules PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/modules"
    FILES modules/common/components.cppm modules/fabricruntime/contracts.cppm
        modules/servicemodel/deployment.cppm modules/node/services.cppm)
target_compile_options(SfComponentModules PRIVATE -fno-delayed-template-parsing)
# The legacy network serializer and DDK AVL wrapper require MSVC delayed parsing.
target_compile_definitions(SfComponentModules PRIVATE OPENSF_KTL_NO_LEGACY_NETWORK)
target_link_libraries(SfComponentModules PRIVATE opensf::asio_module opensf::common_json_interfaces_module)
opensf_import_fabric_types(SfComponentModules)

opensf_sdk_module(async opensf::async opensf::com_module opensf::stdexec_module)
opensf_sdk_module(client opensf::client opensf::async_module)
opensf_sdk_module(runtime opensf::runtime opensf::async_module)
opensf_sdk_module(net opensf::net opensf::asio_module opensf::stdexec_module)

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
