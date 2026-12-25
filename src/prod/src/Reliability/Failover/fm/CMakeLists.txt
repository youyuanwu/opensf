add_subdirectory(lib)
if(NOT BUILD_SF_NATIVE OR BUILD_TESTING)
    add_subdirectory(test)
endif()

