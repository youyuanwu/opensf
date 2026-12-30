include_directories("..")
include_directories(".")

set(LEASE_TEST_SOURCES
  ../LeaseLayerTestCommon.cpp
  ../LeaseLayerApi.Test.cpp
  #../LeaseLayerIoctl.Test.cpp
)

if(BUILD_SF_NATIVE)
    add_sf_test(Lease.Test ${LEASE_TEST_SOURCES} CONFIG "${OPENSF_TEST_DIR}/lease/Lease.Test.exe.cfg")
    target_link_libraries(Lease.Test PRIVATE Lease opensf::asio_module opensf::os_module
        opensf::lease_api_module opensf::win32_errors_module opensf::win32_records_module opensf::win32_security_module)
    # Duration negotiation alone waits 49 seconds per address family.
    set_tests_properties(Lease.Test PROPERTIES TIMEOUT 180)
    return()
endif()

include_directories("../inc/private")
include_directories("../inc/public")
add_compile_options(-rdynamic)

add_definitions(-DBOOST_TEST_ENABLED)
add_definitions(-DNO_INLINE_EVENTDESCCREATE)

add_executable(${exe_Lease.Test}
  ../../../test/BoostUnitTest/btest.cpp

  ${LEASE_TEST_SOURCES}
  )

set_target_properties(${exe_Lease.Test} PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY ${TEST_OUTPUT_DIR}) 

target_link_libraries(${exe_Lease.Test}
  ${lib_Common}
  ${lib_Serialization}
  ${lib_Lease}
  ${lib_Federation}
  ${lib_Transport}
  ${lib_ServiceModel} 
  ${Cxx}
  ${CxxABI}
  ${lib_FabricCommon}
  ${lib_FabricResources}
  ssh2
  ssl
  crypto
  minizip
  z
  m
  rt
  jemalloc
  pthread
  dl
  xml2
  uuid
  ${BoostTest2}
)

