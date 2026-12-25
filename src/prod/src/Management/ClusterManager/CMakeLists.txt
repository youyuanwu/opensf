add_subdirectory (lib) 

if(BUILD_SF_NATIVE AND BUILD_TESTING)
    add_sf_test(ClusterManager.SingleNode.Test
        ClusterManager.SingleNode.Test.cpp
        TestImageBuilder.cpp
        ../ManagementSubsystem/ManagementSubsystem.Test.cpp
        CONFIG test1/ClusterManager.SingleNode.Test.exe.cfg
        RESCAN ManagementSubsystem ClusterManager HealthManager ${SF_NAMING_TEST_ARCHIVES})
    # These cases launch the external managed ImageBuilder. The temp-directory case is purely native.
    set_tests_properties(ClusterManager.SingleNode.Test PROPERTIES
        ENVIRONMENT "BOOST_TEST_RUN_FILTERS=!ClusterManagerTestSuite/ImageBuilderProxyWith*,ImageBuilderProxy1,ImageBuilderProxy2,ImageBuilderProxy3,ImageBuilderProxy4,ImageBuilderProxy5")
endif()

