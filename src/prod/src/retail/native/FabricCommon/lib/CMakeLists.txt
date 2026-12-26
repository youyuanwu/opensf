set( LINUX_SOURCES
  ../FabricCommon.cpp
  ../CommonRuntime.cpp
  ../ConfigLoader.cpp
  ../stdafx.cpp
  ../../../../pal/wc16.c
)

set( LINUX_SOURCES2
  ./TraceTemplates.Linux.c
  ../TraceWrapper.Linux.c
  ../TraceBinaryWrapper.Linux.c
)

if(BUILD_SF_NATIVE)
    # PAL provides the short-wide CRT implementation.
    list(REMOVE_ITEM LINUX_SOURCES ../stdafx.cpp ../../../../pal/wc16.c)
    add_library(FabricCommonStatic STATIC ${LINUX_SOURCES} ${LINUX_SOURCES2})
    set_property(TARGET FabricCommonStatic PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(FabricCommonStatic PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/fabriccommon/configloader.cppm")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/fabriccommon/configloader.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    set_property(TARGET FabricCommonStatic PROPERTY CXX_SCAN_FOR_MODULES ON)
    target_compile_definitions(FabricCommonStatic PRIVATE "$<$<COMPILE_LANGUAGE:C>:SF_USE_SYSTEM_LTTNG>")
    target_link_libraries(FabricCommonStatic PUBLIC Federation ImageModel)
    set_target_properties(FabricCommonStatic PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
    return()
endif()

include_directories("../pch")

add_library(objects_fabriccommonstatic OBJECT ${LINUX_SOURCES})
add_library(objects_fabriccommonstatic2 OBJECT ${LINUX_SOURCES2})
add_library(${lib_FabricCommonStatic} STATIC $<TARGET_OBJECTS:objects_fabriccommonstatic> $<TARGET_OBJECTS:objects_fabriccommonstatic2>)

set_target_properties(${lib_FabricCommonStatic} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
