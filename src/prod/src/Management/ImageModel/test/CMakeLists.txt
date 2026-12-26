include_directories("..")

set(IMAGE_MODEL_TEST_SOURCES
  ../FabricDeploymentSpecification.Test.cpp
  ../ImageModel.Test.cpp
)

if(BUILD_SF_NATIVE)
    add_sf_test(ImageModel.Test ${IMAGE_MODEL_TEST_SOURCES})
    target_link_libraries(ImageModel.Test PRIVATE ImageModel)
    set_property(TARGET ImageModel.Test PROPERTY CXX_SCAN_FOR_MODULES ON)
    return()
endif()

add_compile_options(-rdynamic)
add_definitions(-DBOOST_TEST_ENABLED)
add_definitions(-DNO_INLINE_EVENTDESCCREATE)

add_executable(${exe_ImageModel.Test}
  ../../../../test/BoostUnitTest/btest.cpp
  ${IMAGE_MODEL_TEST_SOURCES}
)

add_precompiled_header(${exe_ImageModel.Test} ../stdafx.h)

set_target_properties(${exe_ImageModel.Test} PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY ${TEST_OUTPUT_DIR}) 

target_link_libraries(${exe_ImageModel.Test}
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
    FILES ./ImageModel.Test.exe.cfg
    DESTINATION ${TEST_OUTPUT_DIR}
)

