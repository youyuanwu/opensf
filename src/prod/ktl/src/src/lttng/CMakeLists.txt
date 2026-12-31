if(NOT TARGET PkgConfig::LTTNG_UST)
    message(FATAL_ERROR "KTL tracing requires lttng-ust. Install liblttng-ust-dev or set OPENSF_KTL_LTTNG=OFF.")
endif()

add_library(objects_ktltrace OBJECT KTrace.Linux.cpp TraceTemplates.Linux.c TraceWrapper.Linux.c)
target_include_directories(objects_ktltrace PRIVATE .)
target_link_libraries(objects_ktltrace PRIVATE PkgConfig::LTTNG_UST)
