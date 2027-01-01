if(BUILD_SF_NATIVE)
    set_property(DIRECTORY PROPERTY INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/opensf/include"
        "${PROJECT_SOURCE_DIR}/ktl/src/inc"
        "${PROJECT_SOURCE_DIR}/ktl/src/linuxinc"
        "${PROJECT_SOURCE_DIR}/ktl/src/logger/inc")
endif()
include_directories (".")
if(NOT BUILD_SF_NATIVE)
    add_subdirectory(udriver)
endif()
add_subdirectory(unify)

if(BUILD_SF_NATIVE)
    set_target_properties(objects_KtlLoggerShimUnify
        PROPERTIES OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON)
endif()
