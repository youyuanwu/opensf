if(BUILD_SF_NATIVE)
    # The shared library owns the probes; the static archive uses dynamic tracepoint linkage.
    add_library(FabricCommon SHARED TraceTemplates.Linux.c)
    if(WIN32)
        target_sources(FabricCommon PRIVATE dllmain.cpp)
        set_source_files_properties(dllmain.cpp PROPERTIES CXX_SCAN_FOR_MODULES ON)
    endif()
    target_compile_definitions(FabricCommon PRIVATE SF_USE_SYSTEM_LTTNG)
    if(TARGET PkgConfig::LTTNG_UST)
        target_link_libraries(FabricCommon PRIVATE PkgConfig::LTTNG_UST)
    endif()
    configure_sf_shared_library(FabricCommon FabricCommon FabricCommonStatic ImageModel
        Federation LeaseAgent Lease Client ClientServerTransport)
    # ELF has no DllMain reference to pull the public entry points from FabricCommonStatic.
    target_link_options(FabricCommon PRIVATE "LINKER:--undefined=FabricGetConfigStore"
        "LINKER:--undefined=FabricPerfCounterCreateCounterSet"
        "LINKER:--undefined=TraceWrapperBinaryStructured")
    return()
endif()

set( LINUX_SOURCES
  ../FabricCommon.cpp
  ../CommonRuntime.cpp
  ../ConfigLoader.cpp
  ../stdafx.cpp
  ../../../../../ktl/src/src/wc16.c
)

set( LINUX_SOURCES2
  ./TraceTemplates.Linux.c
  ../TraceWrapper.Linux.c
  ../TraceBinaryWrapper.Linux.c
)

add_precompiled_header(${lib_FabricCommon} ../stdafx.h)

include_directories("../pch")

add_library(objects_fabriccommon OBJECT ${LINUX_SOURCES})
add_library(objects_fabriccommon2 OBJECT ${LINUX_SOURCES2})
add_library(${lib_FabricCommon} SHARED $<TARGET_OBJECTS:objects_fabriccommon> $<TARGET_OBJECTS:objects_fabriccommon2>)

set_target_properties(${lib_FabricCommon} PROPERTIES 
    LIBRARY_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

set(EXPORTS_FILE ${CMAKE_CURRENT_BINARY_DIR}/${lib_FabricCommon}.exports)
generate_exports_file(${lib_FabricCommon} "${CMAKE_CURRENT_SOURCE_DIR}/FabricCommon.Linux.def" ${EXPORTS_FILE})

set_target_properties(${lib_FabricCommon} PROPERTIES 
    LINK_FLAGS "-Wl,-Bsymbolic -Wl,--version-script=${EXPORTS_FILE}")

target_link_libraries(${lib_FabricCommon}
  ${lib_Federation}
  ${lib_Common}
  ${lib_Transport}
  ${lib_ImageModel}
  ${lib_ServiceModel}
  ${lib_Serialization}
  ${lib_Common}
  ${lib_InternalFabricUUID}
  ${lib_FabricUUID}
  ${lib_FabricResources}
  ${Ktlfull}
  lttng-ust
  ${Cxx}
  ${CxxABI}
  ssh2
  ssl
  crypto
  xml2
  uuid
  rt
  pthread
)

install(TARGETS ${lib_FabricCommon} DESTINATION ${TEST_OUTPUT_DIR})

