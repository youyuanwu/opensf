add_subdirectory(EntreeService)
add_subdirectory(StoreService)
if(BUILD_SF_NATIVE)
    target_link_libraries(objects_EntreeService PRIVATE Federation)
    target_link_libraries(objects_StoreService PRIVATE Federation)
    target_link_libraries(EntreeService PUBLIC Failover Query ImageStore PRIVATE AadWrapperServer)
    target_link_libraries(StoreService PUBLIC Failover Store TStore)
    # The tests use the service-description helper without starting a node gateway.
    set_source_files_properties(NamingService.cpp DIRECTORY EntreeService StoreService
        PROPERTIES COMPILE_OPTIONS "-ffunction-sections;-fdata-sections")
endif()
if(NOT BUILD_SF_NATIVE OR BUILD_TESTING)
    add_subdirectory(test)
endif()
