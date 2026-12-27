set(naming_common_sources
    CacheModeHeader.cpp
    Constants.cpp
    NamingMessage.cpp
    NamingCommonEventSource.cpp
    NamingConfig.cpp
    NamingService.cpp
    NamingServiceCuidCollection.cpp
    NamingUtility.cpp)

if(BUILD_SF_NATIVE)
    set(naming_modules "${CMAKE_SOURCE_DIR}/opensf/modules/naming")
    add_library(objects_NamingCommon OBJECT ${naming_common_sources})
    target_include_directories(objects_NamingCommon PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(objects_NamingCommon PRIVATE Federation)
    set_target_properties(objects_NamingCommon PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    target_sources(objects_NamingCommon PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${naming_modules}/config.cppm")
    set_source_files_properties("${naming_modules}/config.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    set(naming_common_objects $<TARGET_OBJECTS:objects_NamingCommon>)
    set(naming_common_sources "")
else()
    list(TRANSFORM naming_common_sources PREPEND "../")
endif()

add_subdirectory(EntreeService)
add_subdirectory(StoreService)
if(BUILD_SF_NATIVE)
    target_link_libraries(objects_EntreeService PRIVATE Federation)
    target_link_libraries(objects_StoreService PRIVATE Federation)
    target_link_libraries(EntreeService PUBLIC Failover Query ImageStore PRIVATE AadWrapperServer)
    target_link_libraries(StoreService PUBLIC Failover Store TStore)
endif()
if(NOT BUILD_SF_NATIVE OR BUILD_TESTING)
    add_subdirectory(test)
endif()
