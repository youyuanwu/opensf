# pull in InternalKtlLogger.h
include_directories("../../../../ktl/src/logger/src")
include_directories("../inc")
include_directories("../legacy/ktlshim")

add_subdirectory(Bvt-UPassthrough)
add_subdirectory(Stress-UPassthrough)
add_subdirectory(Feature-UPassthrough)
