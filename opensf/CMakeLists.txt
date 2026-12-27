add_library(opensf_com INTERFACE)
add_library(opensf::com ALIAS opensf_com)
target_compile_features(opensf_com INTERFACE cxx_std_20)
target_include_directories(opensf_com INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${PROJECT_SOURCE_DIR}/src/pal/src")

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

pkg_check_modules(ICU_UC REQUIRED IMPORTED_TARGET icu-uc)
add_library(opensf_runtime INTERFACE)
add_library(opensf::runtime ALIAS opensf_runtime)
target_include_directories(opensf_runtime INTERFACE "${PROJECT_SOURCE_DIR}/src/prebuilt/internal")
target_link_libraries(opensf_runtime INTERFACE opensf::async FabricRuntimeShared PkgConfig::ICU_UC)

function(opensf_sdk_module name)
    set(target "opensf_${name}_module")
    add_library(${target} STATIC)
    add_library(opensf::${name}_module ALIAS ${target})
    target_compile_features(${target} PUBLIC cxx_std_23)
    set_property(TARGET ${target} PROPERTY CXX_COMPILER_LAUNCHER "")
    target_compile_options(${target} PRIVATE -fno-delayed-template-parsing)
    # Match stdexec's workaround for Clang module codegen (llvm/llvm-project#214780).
    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 24 AND NOT name MATCHES "^(com|asio)$")
        target_compile_options(${target} PRIVATE -Wno-builtin-macro-redefined -U__cpp_pack_indexing)
    endif()
    target_sources(${target} PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/modules"
        FILES "${CMAKE_CURRENT_SOURCE_DIR}/modules/${name}.cppm")
    target_link_libraries(${target} PUBLIC ${ARGN})
endfunction()

opensf_sdk_module(stdexec STDEXEC::stdexec)

add_library(OpenSFWorkerPool STATIC threadpool/WorkerPool.cpp)
set_property(TARGET OpenSFWorkerPool PROPERTY CXX_SCAN_FOR_MODULES ON)
target_compile_options(OpenSFWorkerPool PRIVATE -fno-delayed-template-parsing)
target_link_libraries(OpenSFWorkerPool PRIVATE opensf::stdexec_module Threads::Threads)

opensf_sdk_module(asio asio::asio)

find_package(reproc++ CONFIG REQUIRED)
find_package(unofficial-whereami CONFIG REQUIRED)
# The pinned whereami target does not publish its include directory.
find_path(WHEREAMI_INCLUDE_DIR whereami.h REQUIRED)
opensf_sdk_module(os)
# Do not inherit the SF/PAL include directories from src/prod.
set_target_properties(opensf_os_module PROPERTIES
    INCLUDE_DIRECTORIES "${WHEREAMI_INCLUDE_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}"
    CXX_SCAN_FOR_MODULES ON)
target_sources(opensf_os_module
    PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/modules" FILES
        modules/os/diagnostics.cppm
        modules/os/environment.cppm
        modules/os/process.cppm
        modules/os/system.cppm
    PRIVATE os/Diagnostics.cpp os/Environment.cpp os/Process.cpp os/RunProcess.cpp os/System.cpp)
target_link_libraries(opensf_os_module PRIVATE asio::asio reproc++ unofficial::whereami::whereami)

opensf_sdk_module(com opensf::com)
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
