set( SOURCES
  ../InternalKtlLogger.cpp
  ../KtlLogIndexes.cpp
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
    # Header-only SF consumers also need the physical module initializer,
    # without pulling in the concrete logger implementation.
    add_library(KtlPhysicalLogModules STATIC)
    target_sources(KtlPhysicalLogModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${ktl_modules}"
        FILES "${ktl_modules}/ktl/physical_log.cppm"
              "${ktl_modules}/ktl/physical_log/types.cppm"
              "${ktl_modules}/ktl/physical_log/stream.cppm"
              "${ktl_modules}/ktl/physical_log/container.cppm"
              "${ktl_modules}/ktl/physical_log/manager.cppm")
    set_target_properties(KtlPhysicalLogModules PROPERTIES
        CXX_SCAN_FOR_MODULES ON CXX_COMPILER_LAUNCHER ""
        ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}")
    target_link_libraries(KtlPhysicalLogModules PUBLIC ktl_headers)

    # Only the implementation and the disk-layout test can import the record format.
    add_library(KtlPhysicalLogFormat OBJECT ../KtlLogFormat.cpp)
    target_sources(KtlPhysicalLogFormat PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${ktl_modules}"
        FILES "${ktl_modules}/ktl/physical_log/format.cppm")
    target_link_libraries(KtlPhysicalLogFormat PUBLIC KtlPhysicalLogModules PRIVATE opensf::os_module)
    target_sources(objects_KtlLoggerUser PRIVATE FILE_SET log_internal TYPE CXX_MODULES
        BASE_DIRS "${ktl_modules}"
        FILES "${ktl_modules}/ktl/physical_log/indexes.cppm"
              "${ktl_modules}/ktl/physical_log/internal.cppm"
              "${ktl_modules}/ktl/physical_log/recovery.cppm")
    set_target_properties(KtlPhysicalLogFormat objects_KtlLoggerUser PROPERTIES
        CXX_SCAN_FOR_MODULES ON CXX_COMPILER_LAUNCHER "")
    target_link_libraries(objects_KtlLoggerUser PRIVATE KtlPhysicalLogFormat opensf::os_module)
endif()
add_library(${lib_KtlLoggerUser} STATIC $<TARGET_OBJECTS:objects_KtlLoggerUser>)
if(BUILD_SF_NATIVE)
    target_link_libraries(${lib_KtlLoggerUser} PUBLIC KtlPhysicalLogModules PRIVATE KtlPhysicalLogFormat)
endif()

set_target_properties(${lib_KtlLoggerUser} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

