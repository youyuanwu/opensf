add_definitions(-DUDRIVER)
add_definitions(-DKTL_BUILD)

set(shared_shim "${CMAKE_CURRENT_SOURCE_DIR}/../../../ktlshim")
include_directories(".." "${shared_shim}")

set( SOURCES
  ${shared_shim}/BaseObjects.cpp

  ../KtlLogMarshal.cpp
  ../ManagerShimUser.cpp
  ../ContainerShimUser.cpp
  ../StreamShimUser.cpp
  ../KtlLogMarshalUser.cpp

  ${shared_shim}/coalescerecords.cpp
  ${shared_shim}/ManagerShimKernel.cpp
  ${shared_shim}/ContainerShimKernel.cpp
  ${shared_shim}/StreamShimKernel.cpp
  ../KtlLogMarshalKernel.cpp
  ${shared_shim}/LLRecord.cpp
  ${shared_shim}/MBInfoAccess.cpp
  ${shared_shim}/globalobj.cpp
  ${shared_shim}/FileObjectTable.cpp
  ${shared_shim}/OverlayManager.cpp
  ${shared_shim}/OverlayContainer.cpp
  ${shared_shim}/OverlayRvdLog.cpp
  ${shared_shim}/overlaylog.cpp
  ${shared_shim}/OverlayStream.cpp
  ${shared_shim}/OverlayStreamFS.cpp
  ${shared_shim}/servicewrapper.cpp
  ${shared_shim}/alias.cpp
  ./InProcDevIoCtl.cpp
)

add_library(objects_KtlLoggerShimUDriver OBJECT ${SOURCES})
add_library(${lib_KtlLoggerShimUDriver} STATIC $<TARGET_OBJECTS:objects_KtlLoggerShimUDriver>)

set_target_properties(${lib_KtlLoggerShimUDriver} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
