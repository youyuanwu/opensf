add_subdirectory (lib) 

if(BUILD_SF_NATIVE AND BUILD_TESTING)
    add_sf_test(ClusterManager.SingleNode.Test LOAD_TRACING
        ClusterManager.SingleNode.Test.cpp
        TestImageBuilder.cpp
        CONFIG test1/ClusterManager.SingleNode.Test.exe.cfg
        RESCAN ${SF_MANAGEMENT_ARCHIVES} ${SF_NAMING_TEST_ARCHIVES})
endif()

