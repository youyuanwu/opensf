add_subdirectory(common)
add_subdirectory(fm)
add_subdirectory(ra)

set( LINUX_SOURCES
    ./CacheMode.cpp
    ./CachedServiceTableEntry.cpp
    ./ChangeNotificationOperation.cpp
    ./FederationWrapper.cpp
    ./LookupVersionStoreProvider.cpp
    ./MatchedServiceTableEntry.cpp
    ./NotificationCacheIndex.cpp
    ./ReliabilitySubsystemWrapper.cpp
    ./ReliabilitySubsystem.cpp
    ./ServiceAdminClient.cpp
    ./ServiceResolver.cpp
    ./ServiceResolverImpl.cpp
    ./ServiceResolverCache.cpp
    ./TestApi.Reliability.cpp
)

add_library(objects_Failover OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_property(TARGET objects_Failover PROPERTY CXX_COMPILER_LAUNCHER "")
    set_property(TARGET objects_Failover PROPERTY CXX_SCAN_FOR_MODULES ON)
    target_sources(objects_Failover PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/failover/notifications.cppm")
    target_link_libraries(objects_Failover PRIVATE SfFailoverModules SfLoadBalancingModules)
else()
    add_precompiled_header(objects_Failover Failover.stdafx.h)
endif()

add_library(${lib_Failover} STATIC $<TARGET_OBJECTS:objects_Failover> $<TARGET_OBJECTS:objects_FailoverCommon> $<TARGET_OBJECTS:objects_FailoverFM> $<TARGET_OBJECTS:objects_FailoverRA>)

set_target_properties(${lib_Failover} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

