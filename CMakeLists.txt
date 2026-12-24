cmake_minimum_required(VERSION 3.21)

set(vcpkg_toolchain "${CMAKE_CURRENT_SOURCE_DIR}/third_party/vcpkg/scripts/buildsystems/vcpkg.cmake")
set(CMAKE_TOOLCHAIN_FILE "${vcpkg_toolchain}" CACHE FILEPATH "vcpkg toolchain")
if(CMAKE_TOOLCHAIN_FILE STREQUAL vcpkg_toolchain AND NOT EXISTS "${vcpkg_toolchain}")
    find_package(Git REQUIRED)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" submodule update --init --depth 1 -- third_party/vcpkg
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMAND_ERROR_IS_FATAL ANY
    )
endif()

project(OpenSF LANGUAGES C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_C_COMPILER_ID STREQUAL "Clang"
   OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "The native KTL build requires Linux and Clang. Use the linux-release preset.")
endif()

find_package(unofficial-libuuid CONFIG REQUIRED)
find_package(Threads REQUIRED)

include(CTest)
set(BUILD_KTL_NATIVE ON)
add_subdirectory(src/prod/ktl/src)
