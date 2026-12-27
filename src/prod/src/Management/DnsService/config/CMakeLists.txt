include_directories(".")
include_directories("precomp")

add_library(objects_DnsServiceConfig OBJECT DnsServiceConfig.cpp)
if(WIN32)
    target_sources(objects_DnsServiceConfig PRIVATE DnsValidateName.Windows.cpp)
else()
    target_sources(objects_DnsServiceConfig PRIVATE DnsValidateName.cpp)
endif()
if(NOT BUILD_SF_NATIVE)
    add_precompiled_header(objects_DnsServiceConfig precomp/stdafx.h)
else()
    pkg_check_modules(ICU_UC REQUIRED IMPORTED_TARGET icu-uc)
    set_target_properties(objects_DnsServiceConfig PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    target_sources(objects_DnsServiceConfig PRIVATE DnsUtf8.cpp
        PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/dns/text.cppm")
    target_link_libraries(objects_DnsServiceConfig PRIVATE PkgConfig::ICU_UC)
endif()
add_library(${lib_DnsServiceConfig} STATIC $<TARGET_OBJECTS:objects_DnsServiceConfig>)
if(WIN32)
    target_link_libraries(${lib_DnsServiceConfig} PRIVATE dnsapi)
endif()
if(BUILD_SF_NATIVE)
    target_link_libraries(${lib_DnsServiceConfig} PRIVATE PkgConfig::ICU_UC)
endif()

set_target_properties(${lib_DnsServiceConfig} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

