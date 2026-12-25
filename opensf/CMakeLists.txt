add_library(opensf_com INTERFACE)
add_library(opensf::com ALIAS opensf_com)
target_compile_features(opensf_com INTERFACE cxx_std_20)
target_include_directories(opensf_com INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${PROJECT_SOURCE_DIR}/src/pal/src")

find_package(stdexec 0.11 CONFIG QUIET)
if(NOT TARGET STDEXEC::stdexec)
    # Use only the headers from the vcpkg revision, not its scheduler or build tools.
    include(FetchContent)
    FetchContent_Declare(stdexec
        URL https://codeload.github.com/NVIDIA/stdexec/tar.gz/1d58877ad898fa3422658d47b28f67deb9c10e80
        URL_HASH SHA512=5d3ed1208b68bbe2429f8f395db3863934af5f85375b90a7aa938c59466a5e835dcc72194b91d10a47c54ba356a2501beb6e830b4e6bc2570a13a7248d2603a5
        SOURCE_SUBDIR include)
    FetchContent_MakeAvailable(stdexec)
    add_library(STDEXEC::stdexec INTERFACE IMPORTED)
    target_include_directories(STDEXEC::stdexec INTERFACE "${stdexec_SOURCE_DIR}/include")
endif()

add_library(opensf_async INTERFACE)
add_library(opensf::async ALIAS opensf_async)
target_include_directories(opensf_async INTERFACE "${PROJECT_SOURCE_DIR}/src/prebuilt/sdk")
target_link_libraries(opensf_async INTERFACE opensf::com STDEXEC::stdexec Threads::Threads)

add_library(opensf_client INTERFACE)
add_library(opensf::client ALIAS opensf_client)
target_link_libraries(opensf_client INTERFACE opensf::async FabricClient)

add_subdirectory(cli)
add_subdirectory(samples/EchoService)
add_subdirectory(samples/CounterService)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
