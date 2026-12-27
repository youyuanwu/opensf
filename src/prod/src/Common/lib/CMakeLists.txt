set( LINUX_SOURCES
  ../AccountHelper.cpp
  ../ActivityId.cpp
  ../ActivityType.cpp
  ../ActivityDescription.cpp
  ../ApiEventSource.cpp
  ../ApiMonitoring.ApiName.cpp
  ../ApiMonitoring.ApiNameDescription.cpp
  ../ApiMonitoring.InterfaceName.cpp
  ../ApiMonitoring.MonitoringComponent.cpp
  ../AssertWF.cpp
  ../AsyncExclusiveLock.cpp
  ../AsyncFabricComponent.cpp
  ../AsyncWorkJobItem.cpp
  ../AsyncOperationWorkJobItem.cpp
  ../AsyncWorkJobItemState.cpp
  ../AsyncWorkJobQueuePerfCounters.cpp
  ../AsyncOperation.cpp
  ../AsyncOperationState.cpp
  ../AsyncWaitHandle.Linux.cpp
  ../BigInteger.cpp
  ../CachedFile.cpp
  ../CabOperations.cpp
  ../CertDirMonitor.Linux.cpp
  ../ComAsyncOperationContext.cpp
  ../ComAsyncOperationWaiter.cpp
  ../ComCompletedAsyncOperationContext.cpp
  ../ComConfigStore.cpp
  ../CommonConfig.cpp
  ../CommonEventSource.cpp
  ../CommonName.cpp
  ../CompletedAsyncOperation.cpp
  ../ComponentConfig.cpp
  ../componentroot.cpp
  ../ComProxyAsyncOperation.cpp
  ../ComProxyConfigStore.cpp
  ../ComProxyXmlLiteReader.cpp
  ../ComProxyXmlLiteWriter.cpp
  ../ComStringResult.cpp
  ../ComUnknownBase.cpp
  ../ComUtility.cpp
  ../ComXmlFileStream.cpp
  ../Config.cpp
  ../ConfigEntryBase.cpp
  ../ConfigEntryUpgradePolicy.cpp
  ../ConfigEventSource.cpp
  ../ConfigOverrideDescription.cpp
  ../ConfigParameter.cpp
  ../ConfigParameterOverride.cpp
  ../ConfigSection.cpp
  ../ConfigSectionOverride.cpp
  ../ConfigSettings.cpp
  ../ConfigSettingsConfigStore.cpp
  ../ConfigSettingsOverride.cpp
  ../ConfigStore.cpp
  ../ContainerEnvironment.cpp
  ../crc.cpp
  ../CryptoBitBlob.cpp
  ../CryptoUtility.cpp
  ../DateTime.cpp
  ../DbgHelper.cpp
  ../Directory.cpp
  ../DllConfig.cpp
  ../Endpoint.cpp
  ../Environment.cpp
  ../ErrorCode.cpp
  ../ErrorCodeDetails.cpp
  ../ErrorCodeValue.cpp
  ../EventLoop.cpp
  ../Expression.cpp
  ../ExtendedEventMetadata.cpp
  ../FabricCodeVersion.cpp
  ../FabricComponent.cpp
  ../FabricComponentState.cpp
  ../FabricConfigVersion.cpp
  ../FabricConstants.cpp
  ../FabricEnvironment.cpp  #Partially migrated, logic related to registry needs to be changed
  ../FabricNodeConfig.cpp
  ../FabricNodeGlobalConfig.cpp
  ../FabricSerializer.cpp
  ../FabricSignal.cpp
  ../FabricVersion.cpp
  ../FabricVersionConstants.cpp
  ../FabricVersionInstance.cpp
  ../FailPointList.cpp
  ../FailPointManager.cpp
  ../File.cpp
  ../FileChangeMonitor.Linux.cpp
  ../FileConfigStore.cpp
  ../FileLock.Linux.cpp
  ../FileReaderWriterLock.Linux.cpp
  ../FileWriter.cpp
  ../Formatter.cpp
  ../Guid.cpp
  ../IpAddressPrefix.cpp
  ../IpUtility.cpp
  ../JobQueuePerfCounters.cpp
  ../JobQueueConfigSettingsHolder.cpp
  ../JobQueueDequePolicyHelper.cpp
  ../KtlSF.Common.cpp
  ../KtlAwaitableProxyAsyncOperation.cpp
  ../KtlProxyAsyncOperation.cpp
  ../LargeInteger.cpp
  ../LinkableAsyncOperation.cpp
  ../CryptoUtility.Linux.cpp
  ../LinuxPackageManagerType.cpp
  ../LogLevel.cpp
  ../ManagedPerformanceCounterSetWrapper.cpp
  ../Math.cpp
  ../MonitoredConfigSettingsConfigStore.cpp
  ../MutexHandle.cpp
  ../NamingUri.cpp
  ../Operators.cpp
  ../PaasConfig.cpp
  ../PAL.cpp
  ../ParameterValidator.cpp
  ../Path.cpp
  ../Parse.cpp
  ../PerformanceCounterAverageTimerData.cpp
  ../PerformanceCounterDefinition.cpp
  ../PerformanceCounterSet.cpp
  ../PerformanceCounterSetDefinition.cpp
  ../PerformanceCounterSetInstance.cpp
  ../PerformanceCounterSetInstanceType.cpp
  ../PerformanceCounterType.cpp
  ../PerformanceProvider.cpp
  ../PerformanceProviderCollection.cpp
  ../PerformanceProviderDefinition.cpp
  ../PerformanceCounterApi.cpp  
  ../processterminationservice.cpp  
  ../Random.cpp
  ../RealConsole.Linux.cpp
  ../RegistryKeyLinux.cpp
  ../SubjectName.cpp
  ../ProcessHandle.cpp
  ../ProcessInfo.cpp
  ../ProcessUtility.cpp #Job/Security related functions not ported
  ../RwLock.cpp
  ../ScopedHeap.cpp  #Not supported
  ../SecureString.cpp
  ../SecurityConfig.cpp
  ../SequenceNumber.cpp
  ../ServiceInfoUtility.cpp
  ../ServicePlacementPolicyHelper.cpp
  ../Socket.cpp
  ../StackTrace.Linux.cpp
  ../StateMachine.cpp
  ../Stopwatch.cpp
  ../StopwatchTime.cpp
  ../StringResource.cpp
  ../StringUtility.cpp
  ../SystemHealthReportCode.cpp
  ../TestPortHelper.cpp
  ../TextTraceWriter.cpp
  ../TextWriter.cpp
  ../ThreadErrorMessages.cpp
  ../Threadpool.cpp
  #../Threadpool.Linux.cpp
  ../ProcessWait.Linux.cpp
  ../Throw.cpp
  ../Thumbprint.cpp
  ../ThumbprintSet.cpp
  ../TimedAsyncOperation.cpp
  ../TimeoutHelper.cpp
  ../TimerQueue.cpp
  ../Timer.Linux.cpp  #Needs improvement
  ../TimeSpan.cpp
  ../TokenHandle.cpp
  ../Trace.cpp
  ../TraceChannelType.cpp
  ../DiagnosticsConfig.cpp
  ../TraceConsoleSink.cpp
  ../TraceCorrelatedEvent.cpp
  ../TraceEvent.cpp
  ../TraceEventContext.cpp
  ../TraceFilterDescription.cpp
  ../TraceKeywords.cpp
  ../TraceManifestGenerator.cpp
  ../TraceSession.cpp
  ../TraceSinkFilter.cpp
  ../TraceTextFileSink.cpp
  ../Types.cpp
  ../Uri.cpp
  ../Uri.Parser.cpp
  ../UriBuilder.cpp
  ../VariableArgument.cpp
  ../VectorStream.cpp
  ../VersionRange.cpp
  ../VersionRangeCollection.cpp
  ../WaitHandle.cpp
  ../WinErrorCategory.cpp  #Remove or rename
  ../X509FindSubjectAltName.cpp
  ../X509FindType.cpp
  ../X509FindValue.cpp
  ../X509Identity.cpp
  ../X509PubKey.cpp
  ../X509StoreLocation.cpp
  ../XmlLiteReader.Linux.cpp
  ../XmlLiteWriter.Linux.cpp
  ../XmlReader.cpp
  ../XmlWriter.cpp
  ../Zip/Zip_Linux.cpp
  
#Not Migrated
 ../AccessToken.cpp
# ../Dacl.cpp
 ../DesktopHandle.cpp
# ../FileVersion.cpp
 ../ImpersonationContext.cpp
 ../JobHandle.cpp
# ../ProfileHandle.cpp
# ../SecurityDescriptor.cpp
  ../SecurityPrincipalHelper.cpp
# ../asyncfile.cpp
# ../AsyncFileOverlappedIO.cpp
# ../AsyncFile.ReadFileAsyncOperation.cpp
# ../OverlappedIO.cpp
  ../SecurityUtility.cpp
#  ../Service.cpp
  ../Sid.Linux.cpp
# ../SMBShareUtility.cpp
)

set (LINUX_SOURCES_THREADPOOL
  ../Threadpool/Win32ThreadpoolWrapper.cpp
  ../Threadpool/Win32ThreadpoolConfig.cpp
  ../Threadpool/Threadpool.cpp
  ../Threadpool/ThreadpoolRequest.cpp
  ../Threadpool/HillClimbing.cpp
  ../Threadpool/MinPal.cpp
  ../Threadpool/UnfairSemaphore.cpp
)

add_library(objects_Common_Threadpool OBJECT ${LINUX_SOURCES_THREADPOOL})

include_directories("..")

add_library(objects_Common OBJECT ${LINUX_SOURCES})

if(NOT BUILD_SF_NATIVE)
    add_precompiled_header(objects_Common ../stdafx.h)
endif()

#add_library(${lib_Common} STATIC $<TARGET_OBJECTS:objects_Common>)
add_library(${lib_Common} STATIC $<TARGET_OBJECTS:objects_Common> $<TARGET_OBJECTS:objects_Common_Threadpool>)
if(BUILD_SF_NATIVE)
    # Resolve the compiler symlink so libc++ and its module come from the same LLVM installation.
    file(REAL_PATH "${CMAKE_CXX_COMPILER}" clang_path)
    get_filename_component(clang_bin "${clang_path}" DIRECTORY)
    find_file(OPENSF_LIBCXX_STD_MODULE std.cppm
        PATHS "${clang_bin}/../share/libc++/v1"
        NO_DEFAULT_PATH REQUIRED)
    get_filename_component(libcxx_module_dir "${OPENSF_LIBCXX_STD_MODULE}" DIRECTORY)

    # Standalone SDK tests also import std without linking Common's modules.
    add_library(SfStd OBJECT)
    target_sources(SfStd PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${libcxx_module_dir}" FILES "${OPENSF_LIBCXX_STD_MODULE}")
    find_package(magic_enum CONFIG REQUIRED)
    add_library(SfFormatting OBJECT)
    target_link_libraries(SfFormatting PUBLIC SfStd PRIVATE magic_enum::magic_enum)
    # The interface produces a compiler-specific .pcm alongside the object.
    set_property(TARGET SfStd SfFormatting PROPERTY CXX_COMPILER_LAUNCHER "")
    # KTL still requires delayed parsing; its modules instantiate the exported operations.
    set(eager_modules
        "${CMAKE_SOURCE_DIR}/opensf/modules/common/formatting.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/common/strings.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/common/xml.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/common/tracing.cppm")
    set_source_files_properties("${OPENSF_LIBCXX_STD_MODULE}" ${eager_modules}
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    target_sources(SfFormatting PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES ${eager_modules}
            "${CMAKE_SOURCE_DIR}/opensf/modules/common/serialization.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/common/json.cppm")
    target_link_libraries(objects_Common PRIVATE SfFormatting)
    target_link_libraries(${lib_Common} PUBLIC SfFormatting SfStd)
    opensf_import_serialization(../ActivityId.cpp ../ActivityDescription.cpp)
    set_source_files_properties(
        ../AccountHelper.cpp
        ../ActivityType.cpp
        ../ApiMonitoring.ApiName.cpp
        ../ApiMonitoring.ApiNameDescription.cpp
        ../ApiMonitoring.InterfaceName.cpp
        ../AssertWF.cpp
        ../AsyncFabricComponent.cpp
        ../AsyncOperation.cpp
        ../AsyncOperationState.cpp
        ../AsyncOperationWorkJobItem.cpp
        ../AsyncWaitHandle.Linux.cpp
        ../AsyncWorkJobItem.cpp
        ../AsyncWorkJobItemState.cpp
        ../AsyncWorkJobQueuePerfCounters.cpp
        ../CabOperations.cpp
        ../CachedFile.cpp
        ../CertDirMonitor.Linux.cpp
        ../ComAsyncOperationContext.cpp
        ../ComConfigStore.cpp
        ../ComProxyConfigStore.cpp
        ../ComProxyXmlLiteReader.cpp
        ../ComProxyXmlLiteWriter.cpp
        ../ComUtility.cpp
        ../ComXmlFileStream.cpp
        ../CommonName.cpp
        ../Config.cpp
        ../ConfigEntryBase.cpp
        ../ConfigEntryUpgradePolicy.cpp
        ../ConfigOverrideDescription.cpp
        ../ConfigParameter.cpp
        ../ConfigParameterOverride.cpp
        ../ConfigSection.cpp
        ../ConfigSectionOverride.cpp
        ../ConfigSettings.cpp
        ../ConfigSettingsConfigStore.cpp
        ../ConfigSettingsOverride.cpp
        ../ConfigStore.cpp
        ../ContainerEnvironment.cpp
        ../CryptoBitBlob.cpp
        ../CryptoUtility.Linux.cpp
        ../CryptoUtility.cpp
        ../DateTime.cpp
        ../DbgHelper.cpp
        ../Directory.cpp
        ../Endpoint.cpp
        ../Environment.cpp
        ../ErrorCode.cpp
        ../ErrorCodeValue.cpp
        ../EventLoop.cpp
        ../Expression.cpp
        ../ExtendedEventMetadata.cpp
        ../FabricCodeVersion.cpp
        ../FabricComponent.cpp
        ../FabricComponentState.cpp
        ../FabricConfigVersion.cpp
        ../FabricConstants.cpp
        ../FabricEnvironment.cpp
        ../FabricNodeConfig.cpp
        ../FabricSerializer.cpp
        ../FabricSignal.cpp
        ../FabricVersion.cpp
        ../FabricVersionInstance.cpp
        ../FailPointList.cpp
        ../File.cpp
        ../FileChangeMonitor.Linux.cpp
        ../FileConfigStore.cpp
        ../FileLock.Linux.cpp
        ../FileReaderWriterLock.Linux.cpp
        ../Guid.cpp
        ../IpAddressPrefix.cpp
        ../IpUtility.cpp
        ../JobQueuePerfCounters.cpp
        ../LargeInteger.cpp
        ../LinkableAsyncOperation.cpp
        ../LinuxPackageManagerType.cpp
        ../LogLevel.cpp
        ../MonitoredConfigSettingsConfigStore.cpp
        ../MutexHandle.cpp
        ../NamingUri.cpp
        ../Operators.cpp
        ../ParameterValidator.cpp
        ../Parse.cpp
        ../Path.cpp
        ../PerformanceCounterSetInstance.cpp
        ../PerformanceCounterSetInstanceType.cpp
        ../PerformanceCounterType.cpp
        ../ProcessInfo.cpp
        ../ProcessUtility.cpp
        ../ProcessWait.Linux.cpp
        ../RealConsole.Linux.cpp
        ../RegistryKeyLinux.cpp
        ../RwLock.cpp
        ../ScopedHeap.cpp
        ../SecureString.cpp
        ../SecurityConfig.cpp
        ../SecurityPrincipalHelper.cpp
        ../SecurityUtility.cpp
        ../ServiceInfoUtility.cpp
        ../ServicePlacementPolicyHelper.cpp
        ../Sid.Linux.cpp
        ../Socket.cpp
        ../StackTrace.Linux.cpp
        ../StateMachine.cpp
        ../StopwatchTime.cpp
        ../StringResource.cpp
        ../SubjectName.cpp
        ../SystemHealthReportCode.cpp
        ../TestPortHelper.cpp
        ../Threadpool.cpp
        ../Throw.cpp
        ../Thumbprint.cpp
        ../ThumbprintSet.cpp
        ../TimeSpan.cpp
        ../Timer.Linux.cpp
        ../TimerQueue.cpp
        ../TokenHandle.cpp
        ../TraceChannelType.cpp
        ../TraceEvent.cpp
        ../TraceEventContext.cpp
        ../TraceKeywords.cpp
        ../TraceManifestGenerator.cpp
        ../TraceSession.cpp
        ../TraceTextFileSink.cpp
        ../Types.cpp
        ../Uri.Parser.cpp
        ../Uri.cpp
        ../VersionRange.cpp
        ../VersionRangeCollection.cpp
        ../WaitHandle.cpp
        ../X509FindSubjectAltName.cpp
        ../X509FindType.cpp
        ../X509FindValue.cpp
        ../X509Identity.cpp
        ../X509PubKey.cpp
        ../X509StoreLocation.cpp
        ../XmlReader.cpp
        ../XmlWriter.cpp
        ../Zip/Zip_Linux.cpp
        ../componentroot.cpp
        PROPERTIES CXX_SCAN_FOR_MODULES ON)

    foreach(target objects_Common objects_Common_Threadpool)
        target_link_libraries(${target} PRIVATE PkgConfig::MINIZIP ZLIB::ZLIB OpenSSL::SSL
            LibXml2::LibXml2 PkgConfig::LIBSSH2)
    endforeach()
    target_link_libraries(${lib_Common}
        PUBLIC PkgConfig::MINIZIP OpenSSL::SSL LibXml2::LibXml2
        PRIVATE ZLIB::ZLIB PkgConfig::LIBSSH2 ${Ktlfull} ${lib_Pal} ${lib_Serialization})
else()
    target_link_libraries(${lib_Common} ${Ktlfull} ${lib_Pal} minizip z)
endif()

set_target_properties(${lib_Common} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
