include_directories("..")

set(IMAGE_STORE_TEST_SOURCES
  ../FileImageStore.Test.cpp
  ../ImageStoreUtility.Test.cpp
)

if(BUILD_SF_NATIVE)
    add_sf_test(ImageStore.Test ${IMAGE_STORE_TEST_SOURCES})
    target_link_libraries(ImageStore.Test PRIVATE ImageStore)
    set_property(TARGET ImageStore.Test PROPERTY CXX_SCAN_FOR_MODULES ON)
    foreach(manifest IN ITEMS ImageStore.Test.ApplicationManifest.xml ImageStore.Test.ServiceManifest.xml)
        configure_sf_test_file("${manifest}" "${manifest}" COPYONLY)
    endforeach()
    # Each parallel upload fixture creates one or two 2.8 GB files before copying them.
    set_tests_properties(ImageStore.Test PROPERTIES TIMEOUT 180
        ENVIRONMENT "BOOST_TEST_RUN_FILTERS=!FileImageStoreTestSuite/TestParallelUploads*")
    return()
endif()

add_compile_options(-rdynamic)
add_definitions(-DBOOST_TEST_ENABLED)
add_definitions(-DNO_INLINE_EVENTDESCCREATE)

add_executable(${exe_ImageStore.Test}
  ../../../../test/BoostUnitTest/btest.cpp
  ${IMAGE_STORE_TEST_SOURCES}
)

add_precompiled_header(${exe_ImageStore.Test} ../stdafx.h)

set_target_properties(${exe_ImageStore.Test} PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY ${TEST_OUTPUT_DIR}) 

target_link_libraries(${exe_ImageStore.Test}
  ${lib_ImageStore}
  ${lib_FileStoreService}
  ${lib_ImageModel}
  ${lib_Common}
  ${lib_ServiceModel}
  ${lib_Serialization}
  ${BoostTest2}
  ${Cxx}
  ${CxxABI}
  ${lib_FabricCommon}
  ${lib_FabricResources}
  ssh2
  minizip
  z
  m
  rt
  jemalloc
  pthread
  dl
  xml2
  uuid
)

install(
    FILES
    ./ImageStore.Test.exe.cfg
    ./ImageStore.Test.ApplicationManifest.xml
    ./ImageStore.Test.ServiceManifest.xml    

    DESTINATION ${TEST_OUTPUT_DIR}
)

