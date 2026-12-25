add_subdirectory (lib)
if(BUILD_SF_NATIVE AND BUILD_TESTING)
    add_subdirectory(test)
endif()

