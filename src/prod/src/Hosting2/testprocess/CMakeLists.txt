include_directories("..")

if(BUILD_SF_NATIVE)
    add_executable(Hosting2.TestProcess ../HostingTestProcess.Test.cpp)
    set_target_properties(Hosting2.TestProcess PROPERTIES
        OUTPUT_NAME Hosting2.TestProcess.exe RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
    return()
endif()

add_compile_options(-rdynamic)

add_executable(${exe_Hosting2.TestProcess}
  # test code
  ../HostingTestProcess.Test.cpp
  )

set_target_properties(${exe_Hosting2.TestProcess} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${TEST_OUTPUT_DIR}) 

target_link_libraries(${exe_Hosting2.TestProcess}
  ${lib_FabricCommon}
  ${lib_Common}
  ${lib_ServiceModel}
  ${lib_Serialization}
  ${lib_FabricResources}
  ${BoostTest2}
  ${Cxx}
  ${CxxABI}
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

