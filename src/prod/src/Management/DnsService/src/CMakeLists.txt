set( LINUX_SOURCES
  DnsCache.cpp
  DnsExchangeOp.cpp
  DnsHealthMonitor.cpp
  DnsNodeCacheMonitor.cpp
  DnsRemoteQueryOp.cpp
  DnsResolveFqdnOp.cpp
  DnsResolveOp.cpp
  DnsService.cpp
  NetworkParams.cpp
  Utility.cpp
  DnsParser/BinaryReader.cpp
  DnsParser/BinaryWriter.cpp
  DnsParser/DnsAnswerRecordA.cpp
  DnsParser/DnsAnswerRecordBase.cpp
  DnsParser/DnsAnswerRecordOpt.cpp
  DnsParser/DnsAnswerRecordSrv.cpp
  DnsParser/DnsAnswerRecordTxt.cpp
  DnsParser/DnsFlags.cpp
  DnsParser/DnsMessage.cpp
  DnsParser/DnsMessageHeader.cpp
  DnsParser/DnsParser.cpp
  DnsParser/DnsQuestionRecord.cpp
  DnsParser/DnsText.cpp
  DnsParser/IDNConversionUtility.cpp
  Fabric/FabricResolve.cpp
  Fabric/FabricResolveOp.cpp
  Fabric/OperationCallback.cpp
  Fabric/FabricGetDnsNameOp.cpp
  StateMachine/StateMachineBase.cpp
  StateMachine/StateMachineQueue.cpp
  Transport/NetIoManager.cpp
  Transport/UdpWriteOp.cpp
  Transport/UdpReadOp.cpp
  Transport/UdpListener.cpp
  Transport/SocketAddress.cpp
  precomp/stdafx.cpp
)

include_directories(BEFORE "../linux_include")
include_directories(BEFORE "../include")
include_directories("../config")
include_directories("include")
include_directories("precomp")
include_directories("StateMachine")

add_library(objects_DnsService OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    add_library(SfDnsContracts OBJECT)
    set_property(TARGET SfDnsContracts PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(SfDnsContracts PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/dns/contracts.cppm")
    target_link_libraries(objects_DnsService PRIVATE SfDnsContracts)
    target_include_directories(objects_DnsService PRIVATE .)
    set_target_properties(objects_DnsService PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    target_sources(objects_DnsService PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/dns/wire.cppm")
else()
    add_precompiled_header(objects_DnsService precomp/stdafx.h)
endif()
add_library(${lib_DnsService} STATIC $<TARGET_OBJECTS:objects_DnsService>)

if(BUILD_SF_NATIVE)
    pkg_check_modules(ICU_UC REQUIRED IMPORTED_TARGET icu-uc)
    target_link_libraries(objects_DnsService PRIVATE Common objects_DnsServiceConfig PkgConfig::ICU_UC opensf::asio_module)
    target_link_libraries(DnsService PUBLIC DnsServiceConfig SfDnsContracts PRIVATE PkgConfig::ICU_UC opensf::asio_module)
    target_include_directories(DnsService INTERFACE ../include ../linux_include ../config)
endif()

set_target_properties(${lib_DnsService} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

