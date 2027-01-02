add_executable(OpenSF.OneboxCertificates Certificates.cpp)
set_target_properties(OpenSF.OneboxCertificates PROPERTIES CXX_SCAN_FOR_MODULES ON OPENSF_EAGER_TEMPLATES ON
    OPENSF_SDK_FREE TRUE INCLUDE_DIRECTORIES "" RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
target_link_libraries(OpenSF.OneboxCertificates PRIVATE OpenSFTestModules ssc::x509_modules)
