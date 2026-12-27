include_directories (".")
add_subdirectory(udriver)
add_subdirectory(unify)

if(BUILD_SF_NATIVE)
    set_source_files_properties(
        "${CMAKE_CURRENT_SOURCE_DIR}/FileObjectTable.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/OverlayManager.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/OverlayStream.cpp"
        TARGET_DIRECTORY objects_KtlLoggerShimUDriver objects_KtlLoggerShimUnify
        PROPERTIES CXX_SCAN_FOR_MODULES ON)
endif()
