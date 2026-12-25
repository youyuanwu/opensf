add_library(opensf_com INTERFACE)
add_library(opensf::com ALIAS opensf_com)
target_compile_features(opensf_com INTERFACE cxx_std_20)
target_include_directories(opensf_com INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${PROJECT_SOURCE_DIR}/src/pal/src")

add_subdirectory(cli)
add_subdirectory(samples/EchoService)
add_subdirectory(samples/CounterService)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
