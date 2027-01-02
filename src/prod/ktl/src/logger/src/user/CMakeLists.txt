set( SOURCES
  ../InternalKtlLogger.cpp
  ../KtlLogManager.cpp
  ../KtlLogManager.AsyncEnumerateLogs.cpp
  ../KtlLogManager.AsyncCreateLog.cpp
  ../KtlLogManager.AsyncQueryLogId.cpp
  ../KtlLogManager.AsyncOpenLog.cpp
  ../KtlLogManager.AsyncDeleteLog.cpp
  ../KtlLog.cpp
  ../KtlLog.AsyncMountLog.cpp
  ../KtlLog.AsyncDeleteLog.cpp
  ../KtlLog.AsyncCreateLog.cpp
  ../KtlLog.AsyncCreateLogStream.cpp
  ../KtlLog.AsyncOpenLogStream.cpp
  ../KtlLog.AsyncDeleteLogStream.cpp
  ../KtlLogStream.cpp
  ../KtlLogStream.AsyncReadStream.cpp
  ../KtlLogStream.AsyncWriteStream.cpp
  ../KtlLogRecovery.cpp
  ../KtlLogStreamRecovery.cpp
)

add_library(objects_KtlLoggerUser OBJECT ${SOURCES})
if(BUILD_SF_NATIVE)
    add_library(KtlPhysicalLogModules OBJECT)
    target_sources(KtlPhysicalLogModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${ktl_modules}"
        FILES "${ktl_modules}/ktl/physical_log.cppm"
              "${ktl_modules}/ktl/physical_log/types.cppm"
              "${ktl_modules}/ktl/physical_log/stream.cppm"
              "${ktl_modules}/ktl/physical_log/container.cppm"
              "${ktl_modules}/ktl/physical_log/manager.cppm")
    set_target_properties(KtlPhysicalLogModules PROPERTIES
        CXX_SCAN_FOR_MODULES ON CXX_COMPILER_LAUNCHER "")
    target_link_libraries(KtlPhysicalLogModules PUBLIC ktl_headers)
    set_property(TARGET objects_KtlLoggerUser PROPERTY CXX_SCAN_FOR_MODULES ON)
    target_link_libraries(objects_KtlLoggerUser PRIVATE KtlPhysicalLogModules opensf::os_module)
endif()
add_library(${lib_KtlLoggerUser} STATIC $<TARGET_OBJECTS:objects_KtlLoggerUser>)
if(BUILD_SF_NATIVE)
    target_link_libraries(${lib_KtlLoggerUser} PUBLIC KtlPhysicalLogModules)
endif()

set_target_properties(${lib_KtlLoggerUser} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

