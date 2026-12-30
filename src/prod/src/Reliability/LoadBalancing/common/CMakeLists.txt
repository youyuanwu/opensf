include_directories("..")

set( LINUX_SOURCES
../LoadMetricStats.cpp
../LoadMetric.cpp
../LoadOrMoveCostDescription.cpp
../PLBConfig.cpp
../ReplicaRole.cpp
../ReplicaDescription.cpp
../Constants.cpp
)

add_library(objects_LoadBalancingCommon OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    add_library(SfLoadBalancingModules OBJECT)
    set_property(TARGET objects_LoadBalancingCommon SfLoadBalancingModules PROPERTY CXX_COMPILER_LAUNCHER "")
    set_property(TARGET objects_LoadBalancingCommon PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_eager_sources(../ReplicaDescription.cpp)
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/loadbalancing/config.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/loadbalancing/loads.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    target_sources(SfLoadBalancingModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES
            "${CMAKE_SOURCE_DIR}/opensf/modules/loadbalancing/config.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/loadbalancing/loads.cppm")
    target_link_libraries(objects_LoadBalancingCommon PRIVATE SfLoadBalancingModules)
    target_link_libraries(SfLoadBalancingModules PRIVATE SfFormatting)
else()
    add_precompiled_header(objects_LoadBalancingCommon stdafx.h FORCEINCLUDE)
endif()

add_library(${lib_LoadBalancingCommon} STATIC $<TARGET_OBJECTS:objects_LoadBalancingCommon>)

set_target_properties(${lib_LoadBalancingCommon} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

          
