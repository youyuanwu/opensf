set( SOURCES
  ./TraceTemplates.Linux.c
  ./TraceWrapper.Linux.c
)

include_directories("../../inc")
include_directories(".")

add_library(objects_ktllttng OBJECT ${SOURCES})
add_library(${lib_KtlLttng} STATIC $<TARGET_OBJECTS:objects_ktllttng>)

set_target_properties(${lib_KtlLttng} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

if (BUILD_KTL_NATIVE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LTTNG_UST REQUIRED IMPORTED_TARGET lttng-ust)
    target_link_libraries(objects_ktllttng PRIVATE PkgConfig::LTTNG_UST)
    target_link_libraries(${lib_KtlLttng} PRIVATE PkgConfig::LTTNG_UST)
else()
    target_link_libraries(${lib_KtlLttng} lttng-ust dl)
endif()


#install(DIRECTORY ${PROJECT_SOURCE_DIR}/External/Ktl.Linux.Libs/lttng/
#    DESTINATION ${TEST_OUTPUT_DIR}
#    FILES_MATCHING
#    PATTERN "*"
#    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ OWNER_EXECUTE WORLD_READ OWNER_EXECUTE)

