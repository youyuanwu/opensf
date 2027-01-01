cmake_minimum_required(VERSION 3.24)

# Keep CTest's directory hierarchy (including the test working directories).
file(GLOB_RECURSE metadata RELATIVE "${CMAKE_BINARY_DIR}"
    "src/CTestTestfile.cmake" "opensf/CTestTestfile.cmake")
set(files CTestTestfile.cmake ${metadata})

foreach(path IN LISTS programs fixtures)
    if(NOT EXISTS "${path}" OR IS_DIRECTORY "${path}")
        message(FATAL_ERROR "Missing native test package input: ${path}")
    endif()
endforeach()

# Scan child processes too. Unresolved dependencies are fatal; Ubuntu supplies
# system libraries on each runner.
file(GET_RUNTIME_DEPENDENCIES
    EXECUTABLES ${programs}
    RESOLVED_DEPENDENCIES_VAR libraries
    POST_EXCLUDE_REGEXES "^/usr/lib/" "^/lib/" "^/lib64/")

# Script mode sees the physical working directory even when out/build is a symlink.
file(REAL_PATH "${CMAKE_BINARY_DIR}" build_root)
foreach(path IN LISTS programs fixtures libraries)
    file(REAL_PATH "${path}" resolved)
    file(RELATIVE_PATH relative "${build_root}" "${resolved}")
    if(relative MATCHES "^\\.\\./")
        message(FATAL_ERROR "Expected a test package file inside the build tree: ${path}")
    endif()
    list(APPEND files "${relative}")
endforeach()

file(ARCHIVE_CREATE OUTPUT native-tests.tar.zst PATHS ${files}
    FORMAT gnutar COMPRESSION Zstd COMPRESSION_LEVEL 3)
