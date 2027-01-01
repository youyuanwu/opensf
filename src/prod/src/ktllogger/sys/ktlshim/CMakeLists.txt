if(BUILD_SF_NATIVE)
    set_property(DIRECTORY PROPERTY OPENSF_EAGER_TEMPLATES ON)
    add_compile_definitions(UNICODE=1 NDEBUG "$<$<CONFIG:Debug>:DBG=1>")
endif()
include_directories (".")
add_compile_definitions(KTL_LOG_METADATA_IS_STREAM=$<BOOL:${WIN32}>)
if(NOT BUILD_SF_NATIVE)
    add_subdirectory(../legacy/ktlshim/udriver udriver)
endif()
add_subdirectory(unify)

if(BUILD_SF_NATIVE)
    target_link_libraries(objects_KtlLoggerShimUnify PRIVATE KtlLoggerUser)
    target_link_libraries(KtlLoggerShimUnify PUBLIC KtlLoggerUser)
    set_target_properties(objects_KtlLoggerShimUnify
        PROPERTIES OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON)

    if(BUILD_TESTING)
        add_executable(KtlLoggerShimUnifyTest "${OPENSF_TEST_DIR}/ktl/KLoggerShimTest.cpp")
        set_target_properties(KtlLoggerShimUnifyTest PROPERTIES
            CXX_SCAN_FOR_MODULES ON
            OPENSF_SDK_FREE TRUE
            INCLUDE_DIRECTORIES "$<TARGET_PROPERTY:objects_KtlLoggerShimUnify,INCLUDE_DIRECTORIES>"
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
        target_compile_definitions(KtlLoggerShimUnifyTest PRIVATE UPASSTHROUGH)
        target_link_libraries(KtlLoggerShimUnifyTest PRIVATE KtlLoggerShimUnify KtlTestMain)
        set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS KtlLoggerShimUnifyTest)
        add_test(NAME KtlLoggerShimUnify COMMAND KtlLoggerShimUnifyTest)
        set_tests_properties(KtlLoggerShimUnify PROPERTIES TIMEOUT 30)
    endif()
endif()
