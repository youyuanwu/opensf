cmake_minimum_required(VERSION 3.24)

set(vcpkg_toolchain "${CMAKE_CURRENT_SOURCE_DIR}/third_party/vcpkg/scripts/buildsystems/vcpkg.cmake")
if(CMAKE_TOOLCHAIN_FILE STREQUAL vcpkg_toolchain AND NOT EXISTS "${vcpkg_toolchain}")
    find_package(Git REQUIRED)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" submodule update --init --depth 1 -- third_party/vcpkg
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMAND_ERROR_IS_FATAL ANY
    )
endif()

# The vcpkg toolchain reads manifest features during project(), before CTest.
option(BUILD_TESTING "Build the testing tree." ON)
if(BUILD_TESTING AND CMAKE_TOOLCHAIN_FILE STREQUAL vcpkg_toolchain)
    list(APPEND VCPKG_MANIFEST_FEATURES tests)
endif()

project(OpenSF LANGUAGES C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_C_COMPILER_ID STREQUAL "Clang"
   OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "The native build requires Linux and Clang. Use the linux-release preset.")
endif()

find_package(PkgConfig REQUIRED)
if(CMAKE_TOOLCHAIN_FILE STREQUAL vcpkg_toolchain)
    find_package(unofficial-libuuid CONFIG REQUIRED)
    set(UUID_LIBRARY unofficial::UUID::uuid)
else()
    pkg_check_modules(UUID REQUIRED IMPORTED_TARGET uuid)
    set(UUID_LIBRARY PkgConfig::UUID)
endif()
find_package(Threads REQUIRED)

include(CTest)
set(BUILD_SF_NATIVE ON)
set(OPENSF_TEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/opensf/tests")
set(LIBRARY_OUTPUT_DIR "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_compile_definitions(K_UseResumable)
add_compile_options(-fshort-wchar -fms-extensions -fno-builtin -fstack-protector-all
    -Wno-macro-redefined
    "$<$<COMPILE_LANGUAGE:CXX>:-stdlib=libc++;-fdelayed-template-parsing>")
add_link_options(-stdlib=libc++)
add_subdirectory(src/prod)
