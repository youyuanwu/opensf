if(BUILD_SF_NATIVE)
    add_subdirectory(Failover)
    add_subdirectory(LoadBalancing)
    add_subdirectory(Replication/lib)

    foreach(target IN ITEMS Failover FailoverCommon FailoverFM FailoverRA
                            LoadBalancing LoadBalancingCommon replication)
        target_link_libraries(objects_${target} PRIVATE Federation)
    endforeach()
    target_link_libraries(FailoverCommon PUBLIC Federation)
    target_link_libraries(LoadBalancingCommon PUBLIC ServiceModel)
    target_link_libraries(LoadBalancing FailoverCommon Client)
    target_link_libraries(Replication PUBLIC Transport PRIVATE FabricUUID InternalFabricUUID)
    target_link_libraries(FailoverFM PUBLIC FailoverCommon LoadBalancing PRIVATE Client ManagementRepairManager)
    target_link_libraries(Failover PUBLIC Federation LoadBalancing Replication
        PRIVATE Client Query Store ManagementRepairManager ResourceMonitorConfig FabricUUID InternalFabricUUID)
    return()
endif()

add_subdirectory(Common)
add_subdirectory(Failover)
add_subdirectory(LoadBalancing)
add_subdirectory(Replication)
