if(BUILD_SF_NATIVE)
    # Keep PLB's seeded, bounded random callbacks and their original shuffle order.
    add_compile_definitions(_LIBCPP_ENABLE_CXX17_REMOVED_RANDOM_SHUFFLE)
    add_subdirectory(common)
    add_subdirectory(lib)
    if(BUILD_TESTING)
        add_subdirectory(test)
    endif()
    return()
endif()

add_subdirectory(lib)
add_subdirectory(test)
add_subdirectory(common)

