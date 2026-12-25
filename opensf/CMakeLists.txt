add_subdirectory(cli)
add_subdirectory(samples/EchoService)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
