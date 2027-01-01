cmake_minimum_required(VERSION 4.5)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_CXX_EXTENSIONS OFF)
    if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
        include(../cmake/ImportStd.cmake)
        add_link_options(-stdlib=libc++)
    endif()
    project(OpenSFOs LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 23)
    include(CTest)
endif()

find_package(asio CONFIG REQUIRED)
find_package(Threads REQUIRED)
find_package(llfio CONFIG REQUIRED)
find_package(reproc CONFIG REQUIRED)
find_package(reproc++ CONFIG REQUIRED)
find_package(unofficial-whereami CONFIG REQUIRED)
# The pinned whereami target does not publish its include directory.
find_path(WHEREAMI_INCLUDE_DIR whereami.h REQUIRED)

if(WIN32)
    set(backend windows)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR APPLE)
    set(backend posix)
else()
    message(FATAL_ERROR "No opensf.os backend for ${CMAKE_SYSTEM_NAME}")
endif()

foreach(target IN ITEMS opensf_os_system_module opensf_os_module)
    add_library(${target} STATIC)
    target_compile_features(${target} PUBLIC cxx_std_23)
    # Do not inherit the SF/PAL include directories from src/prod.
    set_target_properties(${target} PROPERTIES
        INCLUDE_DIRECTORIES ""
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
        CXX_COMPILER_LAUNCHER ""
        CXX_SCAN_FOR_MODULES ON
        OPENSF_EAGER_TEMPLATES ON)
    if(WIN32)
        target_compile_definitions(${target} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
endforeach()
set(modules "${CMAKE_CURRENT_SOURCE_DIR}/../modules")

# KTL core needs page allocation, not file, process or IPC backends.
add_library(opensf::os_system_module ALIAS opensf_os_system_module)
target_sources(opensf_os_system_module
    PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${modules}" FILES
        "${modules}/os/error.cppm" "${modules}/os/system.cppm"
    PRIVATE Error.cpp System.cpp ${backend}/Error.cpp ${backend}/System.cpp)
target_include_directories(opensf_os_system_module PRIVATE "${WHEREAMI_INCLUDE_DIR}")
target_link_libraries(opensf_os_system_module PRIVATE asio::asio unofficial::whereami::whereami)

add_library(opensf::os_module ALIAS opensf_os_module)
target_sources(opensf_os_module
    PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${modules}" FILES
        "${modules}/os.cppm"
        "${modules}/os/block_file.cppm"
        "${modules}/os/diagnostics.cppm"
        "${modules}/os/environment.cppm"
        "${modules}/os/file.cppm"
        "${modules}/os/identity.cppm"
        "${modules}/os/network.cppm"
        "${modules}/os/process.cppm"
        "${modules}/os/socket.cppm"
    PRIVATE Environment.cpp File.cpp Network.cpp RunProcess.cpp ${backend}/Socket.cpp)
# Compile LLFIO with the consumer's wchar_t ABI, including the standalone OS build.
# RunProcess reads REPROC_ETIMEDOUT from the C library, a private dependency of reproc++.
target_link_libraries(opensf_os_module PUBLIC opensf::os_system_module PRIVATE asio::asio llfio::hl reproc++ reproc)
if(WIN32)
    # The LLFIO port installs the NT error headers below its own include tree.
    find_path(NTKERNEL_INCLUDE_DIR ntkernel-error-category/ntkernel_category.hpp
        PATH_SUFFIXES llfio/ntkernel-error-category/include REQUIRED)
    target_include_directories(opensf_os_module PRIVATE "${NTKERNEL_INCLUDE_DIR}")
    target_link_libraries(opensf_os_module PRIVATE llfio::ntkernel-error-category_hl
        advapi32 iphlpapi netapi32 psapi shell32 shlwapi ole32 uuid ws2_32)
else()
    target_link_libraries(opensf_os_module PRIVATE resolv)
endif()
set_source_files_properties(File.cpp PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/${backend}")
if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(opensf_os_module PUBLIC FILE_SET CXX_MODULES FILES
        "${modules}/os/async_file.cppm" "${modules}/os/child_process.cppm" "${modules}/os/ipc_event.cppm"
        "${modules}/os/process_metrics.cppm"
        PRIVATE AsyncFile.cpp ${backend}/AsyncFile.cpp ${backend}/ChildProcess.cpp IpcEvent.cpp
            ${backend}/ProcessMetrics.cpp)
    set_source_files_properties(IpcEvent.cpp PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/${backend}")
    set_source_files_properties("${modules}/os.cppm" PROPERTIES COMPILE_DEFINITIONS OPENSF_HAS_NATIVE_SERVICES)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_path(URING_INCLUDE_DIR liburing.h REQUIRED)
    find_library(URING_LIBRARY uring REQUIRED)
    # Isolate the Asio file service configuration from the socket and timer modules.
    set_source_files_properties(AsyncFile.cpp PROPERTIES INCLUDE_DIRECTORIES "${URING_INCLUDE_DIR}"
        COMPILE_DEFINITIONS "ASIO_ENABLE_VERSION_NAMESPACE;ASIO_HAS_IO_URING")
    target_link_libraries(opensf_os_module PRIVATE "${URING_LIBRARY}")
    set_source_files_properties("${modules}/os/child_process.cppm" PROPERTIES COMPILE_DEFINITIONS OPENSF_HAS_POSIX_SPAWN)
    target_sources(opensf_os_module PUBLIC FILE_SET CXX_MODULES FILES
        "${modules}/os/descriptor_loop.cppm"
        "${modules}/os/ipc_socket.cppm" "${modules}/os/process_wait.cppm"
        PRIVATE posix/BlockFile.cpp posix/DescriptorLoop.cpp posix/IpcSocket.cpp posix/ProcessWait.cpp)
    set_property(SOURCE "${modules}/os.cppm" APPEND PROPERTY COMPILE_DEFINITIONS
        OPENSF_HAS_DESCRIPTOR_LOOP OPENSF_HAS_IPC_SOCKET OPENSF_HAS_PROCESS_WAIT)
    # FabricCommon is loaded with dlopen. Initial-exec TLS in LLFIO's signal
    # guard would require static TLS space for the entire shared library.
    set_property(SOURCE File.cpp APPEND PROPERTY COMPILE_DEFINITIONS WG14_SIGNALS_HAVE_ASYNC_SAFE_THREAD_LOCAL=0)
elseif(WIN32)
    target_sources(opensf_os_module PRIVATE windows/BlockFile.cpp)
else()
    target_sources(opensf_os_module PRIVATE UnsupportedBlockFile.cpp)
endif()
target_sources(opensf_os_module PRIVATE
    ${backend}/Diagnostics.cpp ${backend}/Environment.cpp ${backend}/File.cpp ${backend}/Identity.cpp
    ${backend}/Network.cpp ${backend}/Process.cpp)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND BUILD_TESTING)
    include(../tests/Ut.cmake)
    set(CMAKE_CXX_SCAN_FOR_MODULES ON)
    foreach(name IN LISTS OPENSF_OS_TESTS)
        set(target "OpenSF.${name}.Test")
        add_executable(${target} "../tests/common/${name}.Test.cpp")
        target_link_libraries(${target} PRIVATE OpenSFTestModules opensf::os_module)
        add_test(NAME ${target} COMMAND ${target})
        set_tests_properties(${target} PROPERTIES TIMEOUT 15)
    endforeach()
endif()
