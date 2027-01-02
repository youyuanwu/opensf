if(OPENSF_KTL_LTTNG)
    add_subdirectory(lttng)
else()
    add_library(objects_ktltrace OBJECT KTrace.Disabled.cpp)
endif()
set_target_properties(objects_ktltrace PROPERTIES CXX_SCAN_FOR_MODULES ON CXX_COMPILER_LAUNCHER "")
target_sources(objects_ktltrace PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS "${ktl_modules}"
    FILES "${ktl_modules}/ktl/trace/events.cppm")
add_library(ktltrace STATIC)
target_link_libraries(ktltrace PUBLIC objects_ktltrace)
set_target_properties(ktltrace PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}")

add_subdirectory(user)
