set( LINUX_SOURCES
    ../BuildLayoutSpecification.cpp
    ../ComBuildLayoutSpecification.cpp
    ../ComFabricDeploymentSpecification.cpp
    ../ComRunLayoutSpecification.cpp
    ../ComStoreLayoutSpecification.cpp
    ../ComWinFabLayoutSpecification.cpp
    ../ComWinFabRunLayoutSpecification.cpp
    ../FabricDeploymentSpecification.cpp
    ../ImageModelUtility.cpp
    ../NamePatterns.cpp
    ../RunLayoutSpecification.cpp
    ../StoreLayoutSpecification.cpp
    ../WinFabLayoutSpecification.cpp
    ../WinFabRunLayoutSpecification.cpp
)

include_directories("..")

add_library(objects_ImageModel OBJECT ${LINUX_SOURCES})

add_library(${lib_ImageModel} STATIC $<TARGET_OBJECTS:objects_ImageModel>)

if(BUILD_SF_NATIVE)
    add_library(SfImageModelModules OBJECT)
    set_property(TARGET SfImageModelModules objects_ImageModel PROPERTY CXX_COMPILER_LAUNCHER "")
    target_compile_options(SfImageModelModules PRIVATE -fno-delayed-template-parsing)
    target_sources(SfImageModelModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/imagemodel.cppm")
    target_sources(objects_ImageModel PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/imagemodel/names.cppm"
              "${CMAKE_SOURCE_DIR}/opensf/modules/imagemodel/contracts.cppm")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/imagemodel/names.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    set_property(TARGET objects_ImageModel PROPERTY CXX_SCAN_FOR_MODULES ON)
    target_compile_definitions(objects_ImageModel PRIVATE OPENSF_IMPORT_COMMON_CONTRACTS)
    target_link_libraries(objects_ImageModel PRIVATE SfImageModelModules SfCommonContracts)
    target_link_libraries(${lib_ImageModel} PUBLIC SfImageModelModules PRIVATE SfCommonContracts)
else()
    add_precompiled_header(objects_ImageModel ../stdafx.h)
endif()

set_target_properties(${lib_ImageModel} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

