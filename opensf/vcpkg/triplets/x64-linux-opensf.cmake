set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_CMAKE_SYSTEM_NAME Linux)
set(VCPKG_CHAINLOAD_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/../clang.cmake")
set(VCPKG_C_FLAGS "-fshort-wchar")
set(VCPKG_CXX_FLAGS "-stdlib=libc++ -fshort-wchar")

# As in ImportStd.cmake, use LLVM's manifest rather than Ubuntu's system
# symlink, whose relative paths do not resolve to the libc++ module sources.
if(PORT MATCHES "^(llfio|outcome)$")
    find_program(opensf_clang clang++ NO_CACHE REQUIRED)
    file(REAL_PATH "${opensf_clang}" clang_path)
    get_filename_component(clang_bin "${clang_path}" DIRECTORY)
    find_file(opensf_libcxx_modules libc++.modules.json PATHS "${clang_bin}/../lib" NO_DEFAULT_PATH NO_CACHE REQUIRED)
    list(APPEND VCPKG_CMAKE_CONFIGURE_OPTIONS "-DCMAKE_CXX_STDLIB_MODULES_JSON=${opensf_libcxx_modules}")
endif()
