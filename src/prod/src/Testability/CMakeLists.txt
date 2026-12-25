add_subdirectory(lib)

if(BUILD_SF_NATIVE AND BUILD_TESTING)
    add_sf_test(Testability.Test TestabilitySubsystem.Test.cpp
        RESCAN Testability ${SF_QUERY_TEST_ARCHIVES} FailoverCommon)
    set_tests_properties(Testability.Test PROPERTIES RESOURCE_LOCK FederationTestPorts)
endif()
