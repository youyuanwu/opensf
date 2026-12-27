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

add_library(OpenSFTcpServer STATIC samples/TcpServer.cpp)
set_property(TARGET OpenSFTcpServer PROPERTY CXX_COMPILER_LAUNCHER "")
set_property(TARGET OpenSFTcpServer PROPERTY CXX_SCAN_FOR_MODULES ON)
set_source_files_properties(modules/samples/tcpserver.cppm PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
target_sources(OpenSFTcpServer PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/modules"
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/modules/samples/tcpserver.cppm")
target_link_libraries(OpenSFTcpServer PUBLIC opensf::net SfStd)

add_library(opensf_client INTERFACE)
add_library(opensf::client ALIAS opensf_client)
target_link_libraries(opensf_client INTERFACE opensf::async FabricClient)

pkg_check_modules(ICU_UC REQUIRED IMPORTED_TARGET icu-uc)
add_library(opensf_runtime INTERFACE)
add_library(opensf::runtime ALIAS opensf_runtime)
target_include_directories(opensf_runtime INTERFACE "${PROJECT_SOURCE_DIR}/src/prebuilt/internal")
target_link_libraries(opensf_runtime INTERFACE opensf::async FabricRuntimeShared PkgConfig::ICU_UC)

add_subdirectory(cli)
add_subdirectory(samples/EchoService)
add_subdirectory(samples/CounterService)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
