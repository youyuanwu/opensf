# Keep the source revisions aligned with the pinned vcpkg stdexec port.
if(VCPKG_TARGET_IS_WINDOWS)
    vcpkg_check_linkage(ONLY_STATIC_LIBRARY)
endif()

vcpkg_from_github(
    OUT_SOURCE_PATH source
    REPO NVIDIA/stdexec
    REF 1d58877ad898fa3422658d47b28f67deb9c10e80
    SHA512 5d3ed1208b68bbe2429f8f395db3863934af5f85375b90a7aa938c59466a5e835dcc72194b91d10a47c54ba356a2501beb6e830b4e6bc2570a13a7248d2603a5
    PATCHES standalone-asio.patch clang-modules.patch
)
vcpkg_from_github(
    OUT_SOURCE_PATH rapids
    REPO rapidsai/rapids-cmake
    REF v24.02.01
    SHA512 bb8f2b1177f6451d61f2de26f39fd6d31c2f0fb80b4cd1409edc3e6e4f726e80716ec177d510d0f31b8f39169cd8b58290861f0f217daedbd299e8e426d25891
)

vcpkg_check_features(OUT_FEATURE_OPTIONS options FEATURES standalone-asio STDEXEC_ENABLE_ASIO)
vcpkg_cmake_configure(
    SOURCE_PATH "${source}"
    OPTIONS
        ${options}
        -DSTDEXEC_ASIO_IMPLEMENTATION=standalone
        -DSTDEXEC_BUILD_TESTS=OFF
        -DSTDEXEC_BUILD_EXAMPLES=OFF
        -DSTDEXEC_BUILD_CLANGD_HELPER=OFF
        -DSTDEXEC_BUILD_PARALLEL_SCHEDULER=ON
        "-DFETCHCONTENT_SOURCE_DIR_RAPIDS-CMAKE=${rapids}"
)
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(CONFIG_PATH lib/cmake/stdexec)
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include" "${CURRENT_PACKAGES_DIR}/debug/share")
vcpkg_install_copyright(FILE_LIST "${source}/LICENSE.txt")
