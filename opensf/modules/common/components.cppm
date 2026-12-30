module;

#include <HandleValues.h>
#include <winerror.h>
#include "Common/AssertWF.h"
#include "Common/TraceEventContext.h"
#include "Common/KtlFabricSerializer.h"
#include "Common/CommonConfig.h"
#include "Common/SynchronizedMap.h"
#include "Common/ConfigSettings.h"
#include "Common/Atomics.h"
#include "Common/Path.h"
#include "Common/RootedObjectHolderT.h"
#include "Common/AsyncFabricComponent.h"
#include "Common/FabricNodeConfig.h"
#include "Common/X509FindType.h"
#include "Common/StateMachine.h"
#include "Common/ActivityDescription.h"
#include "Common/ResourceHolder.h"
#include "Common/FileChangeMonitor.h"
#include "Common/FileConfigStore.h"
#include "Common/Random.h"
#include "Common/SystemHealthReportCode.h"
#include "Common/AsyncWaitHandle.h"
#include "Common/ProcessWait.h"
#include "Common/RootedObject.h"
#include "Common/EnvironmentMap.h"
#include "Common/AccessToken.h"
#include "Common/ProcessHandle.h"
#include "Common/SecurityDescriptor.h"
#include "Common/Sid.h"
#include "Common/Threadpool.h"
#include "Common/Timer.h"
#include "Common/FabricComponent.h"
#include "Common/AccountHelper.h"
#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/FileWriter.h"
#include "Common/SecurityUtility.h"
#include "Common/ComUnknownBase.h"
#include "Common/AsyncOperationWaiter.h"
#include "Common/TraceSession.h"
#include "Common/ContainerEnvironment.h"
#include "Common/CryptoUtility.h"
#include "Common/IpUtility.h"
#include "Common/KtlSF.Common.h"
#include "Common/SecurityConfig.h"
#include "Common/StringResource.h"
#include "Common/SequenceNumber.h"
#include "Common/FabricEnvironment.h"
#include "Common/SecurityPrincipalHelper.h"
#include "Common/CryptoUtility.Linux.h"
#include "Common/FabricConstants.h"
#include "Common/CabOperations.h"
#include "Common/RegistryKey.h"
#include "Common/ProcessUtility.h"
#include "Common/ProcessTerminationService.h"
#include "Common/JobQueue.h"
#include "Common/LinkableAsyncOperation.h"
#include "Common/ParallelVectorAsyncOperation.h"
#include "Common/ParameterValidator.h"
#include "Common/ReaderQueue.h"
#include "Common/ComAsyncOperationContext.h"
#include "Common/ComAsyncOperationWaiter.h"
#include "Common/ComComponentRoot.h"
#include "Common/ComProxyAsyncOperation.h"
#include "Common/ComStringResult.h"
#include "Common/ComCompletedAsyncOperationContext.h"
using std::make_unique;
#include "Common/Serializable.h"
import opensf.common.json;
#include "Common/DesktopHandle.h"
#include "Common/JobHandle.h"
#include "Common/WorkstationHandle.h"
#include "Common/CompletedAsyncOperation.h"
#include "Common/ComProxyConfigStore.h"
#include "Common/X509PubKey.h"
#include "Common/FileWriterLock.h"
#include "Common/FileReaderLock.h"
#include "Common/Service.h"
#include "Common/RealConsole.Linux.h"
#include "Common/CertDirMonitor.Linux.h"
#include "Common/IoBuffers.h"
#include "Common/Bique.h"
#include "Common/Socket.h"
#include "Common/EventLoop.h"
#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "Common/TestPortHelper.h"
#include "Common/ErrorCodeDetails.h"
#include "Common/PaasConfig.h"

export module opensf.common.components;
export import opensf.fabrictypes.internal;

export using ::ArrayPair;
export using ::ArrayUtility;
export using ::FabricSerializableTraits;
export using ::FabricSerializationHelper;
export using ::FabricSerializationStatus;
export using ::FabricSerializationTraits;
export using ::GUID;
export using ::HANDLE;
export using ::HRESULT;
export using ::IID;
export using ::IID_IUnknown;
export using ::IUnknown;
export using ::KGuid;
export using ::KArray;
export using ::KBuffer;
export using ::KMemRef;
export using ::KSharedPtr;
export using ::KtlSystem;
export using ::KtlSystemBase;
export using ::PSID;
export using ::PSECURITY_DESCRIPTOR;
export using ::LARGE_INTEGER;
export using ::Trace;
export using ::WELL_KNOWN_SID_TYPE;
export using ::WinAnonymousSid;
export using ::WinBuiltinAdministratorsSid;
export using ::WinLocalServiceSid;
export using ::WinLocalSid;
export using ::WinLocalSystemSid;
export using ::WinNetworkServiceSid;
export using ::WinWorldSid;
export using ::byte;
export using ::operator!=;
export using ::operator==;

export namespace Common
{
    inline void CopyBuffer(void * destination, size_t capacity, void const * source, size_t size)
    {
        KMemCpySafe(destination, capacity, source, size);
    }

    template<class F>
    auto OnScopeExit(F && cleanup)
    {
        return __MakeKFinally(std::forward<F>(cleanup));
    }

    using ::Common::AccessToken;
    using ::Common::AccessTokenSPtr;
    using ::Common::AccountHelper;
    using ::Common::AcquireExclusiveLock;
    using ::Common::AcquireReadLock;
    using ::Common::AcquireWriteLock;
    using ::Common::ActivityDescription;
    using ::Common::ActivityId;
    using ::Common::Assert;
    using ::Common::AsyncAutoResetEvent;
    using ::Common::AsyncCallback;
    using ::Common::AsyncFabricComponent;
    using ::Common::AsyncManualResetEvent;
    using ::Common::AsyncOperation;
    using ::Common::AsyncOperationRoot;
    using ::Common::AsyncOperationSPtr;
    using ::Common::AsyncOperationWaiter;
    using ::Common::AsyncOperationWaiterSPtr;
    using ::Common::AutoResetEvent;
    using ::Common::BioMemToByteBuffer2;
    using ::Common::BiqueRange;
    using ::Common::BufferedSecurityDescriptor;
    using ::Common::BufferedSid;
    using ::Common::ByteBuffer;
    using ::Common::ByteBuffer2;
    using ::Common::ByteBufferUPtr;
    using ::Common::ByteStream;
    using ::Common::CabOperations;
    using ::Common::CertContextUPtr;
    using ::Common::CertContexts;
    using ::Common::CertDirMonitor;
    using ::Common::ComAsyncOperationContext;
    using ::Common::ComAsyncOperationContextCPtr;
    using ::Common::ComAsyncOperationWaiter;
    using ::Common::ComCompletedAsyncOperationContext;
    using ::Common::ComComponentRoot;
    using ::Common::ComPointer;
    using ::Common::ComProxyAsyncOperation;
    using ::Common::ComProxyConfigStore;
    using ::Common::ComSecureStringResult;
    using ::Common::ComStringCollectionResult;
    using ::Common::ComStringResult;
    using ::Common::ComUnknownBase;
    using ::Common::ComUtility;
    using ::Common::CommonConfig;
    using ::Common::CommonTimedJobItem;
    using ::Common::CompletedAsyncOperation;
    using ::Common::ComponentConfig;
    using ::Common::ComponentRoot;
    using ::Common::ComponentRootSPtr;
    using ::Common::Config;
    using ::Common::ConfigEntry;
    using ::Common::ConfigGroup;
    using ::Common::ConfigSettings;
    using ::Common::ConfigStoreSPtr;
    using ::Common::ContainerEnvironment;
    using ::Common::CryptoUtility;
    using ::Common::DateTime;
    using ::Common::Default;
    using ::Common::DefaultJobItem;
    using ::Common::DefaultTimedJobQueue;
    using ::Common::DequePolicy;
    using ::Common::DesktopHandleUPtr;
    using ::Common::Directory;
    using ::Common::Double_Parse;
    using ::Common::Endpoint;
    using ::Common::EndpointHash;
    using ::Common::EnumInStringFormat;
    using ::Common::EnumJsonSerializer;
    using ::Common::EnumToWStringHelper;
    using ::Common::Environment;
    using ::Common::EnvironmentMap;
    using ::Common::EnvironmentVariable;
    using ::Common::ErrorCode;
    using ::Common::ErrorCodeDetails;
    using ::Common::Event;
    using ::Common::EventArgs;
    using ::Common::EventHandler;
    using ::Common::EventLoop;
    using ::Common::EventLoopPool;
    using ::Common::EventT;
    using ::Common::ExclusiveFile;
    using ::Common::ExclusiveLock;
    using ::Common::ExtendedEventMetadata;
    using ::Common::FabricComponent;
    using ::Common::FabricComponentState;
    using ::Common::FabricCodeVersion;
    using ::Common::FabricConstants;
    using ::Common::FabricEnvironment;
    using ::Common::FabricNodeConfig;
    using ::Common::FabricNodeConfigSPtr;
    using ::Common::FabricSerializer;
    using ::Common::KtlFabricSerializer;
    using ::Common::FabricVersion;
    using ::Common::FabricVersionInstance;
    using ::Common::FifoLifo;
    using ::Common::File;
    using ::Common::FileChangeMonitor2;
    using ::Common::FileChangeMonitor2SPtr;
    using ::Common::FileConfigStore;
    using ::Common::FileReaderLock;
    using ::Common::FileWriter;
    using ::Common::FileWriterLock;
    using ::Common::FormatOptions;
    using ::Common::GetSFDefaultKtlSystem;
    using ::Common::Global;
    using ::Common::GlobalString;
    using ::Common::GlobalWString;
    using ::Common::Guid;
    using ::Common::HHandler;
    using ::Common::Handle;
    using ::Common::HandleUPtr;
    using ::Common::IConfigUpdateSink;
    using ::Common::IFabricJsonSerializable;
    using ::Common::IPPrefix;
    using ::Common::IPv4AnyAddress;
    using ::Common::IPv6AnyAddress;
    using ::Common::InRange;
    using ::Common::GreaterThan;
    using ::Common::OperationContextCallback;
    using ::Common::InstallTestCertInScope;
    using ::Common::Int32_Parse;
    using ::Common::IsLessCaseInsensitiveComparer;
    using ::Common::JobHandle;
    using ::Common::JobHandleUPtr;
    using ::Common::JobItem;
    using ::Common::JobQueue;
    using ::Common::LinkableAsyncOperation;
    using ::Common::LinkableAsyncOperationSPtr;
    using ::Common::JsonHelper;
    using ::Common::JsonReaderVisitor;
    using ::Common::JsonSerializerFlags;
    using ::Common::JsonWriterVisitor;
    using ::Common::LargeInteger;
    using ::Common::LinuxCryptUtil;
    using ::Common::ManualResetEvent;
    using ::Common::MutexHandleUPtr;
    using ::Common::NOTHROW;
    using ::Common::NamingUri;
    using ::Common::NoLessThan;
    using ::Common::OperationContext;
    using ::Common::PCCertContext;
    using ::Common::PaasConfig;
    using ::Common::ParallelVectorAsyncOperation;
    using ::Common::ParameterValidator;
    using ::Common::Path;
    using ::Common::PerformanceCounterData;
    using ::Common::PerformanceCounterDefinition;
    using ::Common::PerformanceCounterSet;
    using ::Common::PerformanceCounterSetDefinition;
    using ::Common::PerformanceCounterSetInstanceSPtr;
    using ::Common::PerformanceProviderDefinition;
    using ::Common::PrivKeyContext;
    using ::Common::ProcessHandle;
    using ::Common::ProcessHandleUPtr;
    using ::Common::ProcessTerminationService;
    using ::Common::ProcessUtility;
    using ::Common::ProcessWait;
    using ::Common::ProcessWaitSPtr;
    using ::Common::Random;
    using ::Common::ReaderQueue;
    using ::Common::ReferenceArray;
    using ::Common::RealConsole;
    using ::Common::ReferencePointer;
    using ::Common::RegistryKey;
    using ::Common::ResourceHolder;
    using ::Common::RootedObject;
    using ::Common::RootedObjectHolder;
    using ::Common::RwLock;
    using ::Common::ScopedHeap;
    using ::Common::SecureString;
    using ::Common::SecurityConfig;
    using ::Common::SecurityDescriptorSPtr;
    using ::Common::SecurityPrincipalHelper;
    using ::Common::SecurityUtility;
    using ::Common::SequenceNumber;
    using ::Common::ServiceBase;
    using ::Common::Sid;
    using ::Common::SidSPtr;
    using ::Common::SidUPtr;
    using ::Common::Socket;
    using ::Common::Sockets;
    using ::Common::StateMachine;
    using ::Common::StopwatchTime;
    using ::Common::StringCollection;
    using ::Common::StringLiteral;
    using ::Common::StringMap;
    using ::Common::StringResource;
    using ::Common::SfResult;
    using ::Common::SfStatus;
    using ::Common::StringUtility;
    using ::Common::StringWriter;
    using ::Common::SynchronizedMap;
    using ::Common::TestPortHelper;
    using ::Common::TextLevelTraceWriter;
    using ::Common::TextTraceComponent;
    using ::Common::TextTraceWriter;
    using ::Common::TextWriter;
    using ::Common::Threadpool;
    using ::Common::ThreadpoolCallback;
    using ::Common::Thumbprint;
    using ::Common::TimeSpan;
    using ::Common::TimeSpanGreaterThan;
    using ::Common::TimeSpanNoLessThan;
    using ::Common::TimedAsyncOperation;
    using ::Common::TimeoutHelper;
    using ::Common::Timer;
    using ::Common::TimerSPtr;
    using ::Common::Uri;
    using ::Common::TraceError;
    using ::Common::TraceEvent;
    using ::Common::TraceEventContext;
    using ::Common::TraceEventWriter;
    using ::Common::TraceInfo;
    using ::Common::TraceNoise;
    using ::Common::TraceSession;
    using ::Common::TraceWarning;
    using ::Common::UIntGreaterThan;
    using ::Common::UIntNoLessThan;
    using ::Common::WStringLiteral;
    using ::Common::WStringToEnumHelper;
    using ::Common::Win32Long;
    using ::Common::WorkstationHandleUPtr;
    using ::Common::WriteToTextWriter;
    using ::Common::X509Default;
    using ::Common::X509Context;
    using ::Common::X509FindValue;
    using ::Common::X509PubKey;
    using ::Common::X509StackShallowUPtr;
    using ::Common::atomic_bool;
    using ::Common::atomic_long;
    using ::Common::atomic_uint64;
    using ::Common::bique;
    using ::Common::byte;
    using ::Common::const_buffer;
    using ::Common::formatString;
    using ::Common::is_blittable;
    using ::Common::literal_holder;
    using ::Common::make_com;
    using ::Common::make_global;
    using ::Common::make_unique;
    using ::Common::mutable_buffer;
    using ::Common::operator!=;
    using ::Common::operator<<;
    using ::Common::operator==;
    using ::Common::operator>>;
    using ::Common::wformatString;
}

export namespace Common::ActivityType
{
    using ::Common::ActivityType::Enum;
    using enum ::Common::ActivityType::Enum;
    using ::Common::ActivityType::Trace;
}

export namespace Common::ConfigEntryUpgradePolicy
{
    using ::Common::ConfigEntryUpgradePolicy::Enum;
    using enum ::Common::ConfigEntryUpgradePolicy::Enum;
}

export namespace Common::ErrorCodeValue
{
    using ::Common::ErrorCodeValue::Enum;
    using enum ::Common::ErrorCodeValue::Enum;
    using ::Common::ErrorCodeValue::Trace;
}

export namespace Common::FileAccess
{
    using ::Common::FileAccess::Enum;
    using enum ::Common::FileAccess::Enum;
}

export namespace Common::FileAttributes
{
    using ::Common::FileAttributes::Enum;
    using enum ::Common::FileAttributes::Enum;
}

export namespace Common::FileMode
{
    using ::Common::FileMode::Enum;
    using enum ::Common::FileMode::Enum;
}

export namespace Common::FileShare
{
    using ::Common::FileShare::Enum;
    using enum ::Common::FileShare::Enum;
}

export namespace Common::SeekOrigin
{
    using ::Common::SeekOrigin::Enum;
    using enum ::Common::SeekOrigin::Enum;
}

export namespace Common::IpUtility
{
    using ::Common::IpUtility::GetAdapterAddressOnTheSameNetwork;
    using ::Common::IpUtility::GetFirstNonLoopbackAddress;
    using ::Common::IpUtility::GetIpAddressOnAdapter;
    using ::Common::IpUtility::GetIpAddressesPerAdapter;
}

export namespace Common::LinuxPackageManagerType
{
    using ::Common::LinuxPackageManagerType::Enum;
    using enum ::Common::LinuxPackageManagerType::Enum;
    using ::Common::LinuxPackageManagerType::Trace;
}

export namespace Common::LogLevel
{
    using ::Common::LogLevel::Enum;
    using enum ::Common::LogLevel::Enum;
}

export namespace Common::SystemHealthReportCode
{
    using ::Common::SystemHealthReportCode::Enum;
    using enum ::Common::SystemHealthReportCode::Enum;
    using ::Common::SystemHealthReportCode::Trace;
}

export namespace Common::TraceChannelType
{
    using ::Common::TraceChannelType::Enum;
    using enum ::Common::TraceChannelType::Enum;
}

export namespace Common::TraceKeywords
{
    using ::Common::TraceKeywords::Enum;
    using enum ::Common::TraceKeywords::Enum;
}

export namespace Common::TraceTaskCodes
{
    using ::Common::TraceTaskCodes::Enum;
    using enum ::Common::TraceTaskCodes::Enum;
}

export namespace Common::X509FindType
{
    using ::Common::X509FindType::Enum;
    using enum ::Common::X509FindType::Enum;
    using ::Common::X509FindType::Parse;
    using ::Common::X509FindType::WriteToTextWriter;
}

export namespace Common::X509StoreLocation
{
    using ::Common::X509StoreLocation::Enum;
    using enum ::Common::X509StoreLocation::Enum;
}

export namespace Common::SocketShutdown
{
    using ::Common::SocketShutdown::Enum;
    using enum ::Common::SocketShutdown::Enum;
}

export namespace Common::SocketType
{
    using ::Common::SocketType::Enum;
    using enum ::Common::SocketType::Enum;
}

export namespace Common::AddressFamily
{
    using ::Common::AddressFamily::Enum;
    using enum ::Common::AddressFamily::Enum;
}

export namespace Common::PerformanceCounterType
{
    using ::Common::PerformanceCounterType::Enum;
    using enum ::Common::PerformanceCounterType::Enum;
}

export namespace Common::PerformanceCounterSetInstanceType
{
    using ::Common::PerformanceCounterSetInstanceType::Enum;
    using enum ::Common::PerformanceCounterSetInstanceType::Enum;
}

export namespace Serialization
{
    using ::Serialization::FabricIOBuffer;
    using ::Serialization::FabricSerializableStream;
    using ::Serialization::FabricStream;
    using ::Serialization::IFabricSerializableStreamUPtr;
    using ::Serialization::IFabricStream;
    using ::Serialization::IFabricStreamUPtr;
    using ::Serialization::FabricSerializable;
    using ::Serialization::FabricTypeInformation;
    using ::Serialization::IFabricSerializable;
    using ::Serialization::IFabricSerializableStream;
    using ::Serialization::Status;
    using ::Serialization::UInt32;
}

export namespace Common
{
    template<class... Args>
    KMemChannel::UPtr MakeMemoryChannel(Args... args)
    {
        auto & allocator = GetSFDefaultKtlSystem().NonPagedAllocator();
        return KMemChannel::UPtr(_new(WF_SERIALIZATION_TAG, allocator) KMemChannel(allocator, args...));
    }
}

export namespace opensf::abi
{
    inline constexpr auto AccessDenied = STATUS_ACCESS_DENIED;
    inline constexpr auto BufferOverflow = STATUS_BUFFER_OVERFLOW;
    inline constexpr auto BufferTooSmall = K_STATUS_BUFFER_TOO_SMALL;
    inline constexpr auto DataError = STATUS_DATA_ERROR;
    inline constexpr auto InvalidParameter = STATUS_INVALID_PARAMETER;
    inline constexpr auto NoMoreExtensionBuffers = K_STATUS_NO_MORE_EXTENSION_BUFFERS;
    inline constexpr auto NotSupported = STATUS_NOT_SUPPORTED;
    inline constexpr auto Pending = STATUS_PENDING;
    inline constexpr auto Unsuccessful = STATUS_UNSUCCESSFUL;
    inline constexpr auto SocketInvalidArgument = WSAEINVAL;
    inline constexpr auto AddressFamilyNotSupported = WSAEAFNOSUPPORT;
    inline constexpr auto ConnectionAborted = WSAECONNABORTED;
    inline constexpr auto OperationAborted = ERROR_OPERATION_ABORTED;
    inline constexpr auto FalseResult = S_FALSE;
    inline const auto InvalidHandle = INVALID_HANDLE_VALUE;
    inline constexpr auto DebugPrivilege = opensf::win32::DebugPrivilege;
    inline constexpr auto ReadControl = opensf::win32::ReadControl;
    inline constexpr auto WriteDac = opensf::win32::WriteDac;
    inline constexpr auto TokenDuplicate = opensf::win32::TokenDuplicate;
    inline constexpr auto ServiceAccountPassword = Common::AccountHelper::ServiceAccountPassword;
    inline constexpr auto GenericAll = opensf::win32::GenericAll;
    inline constexpr auto GenericRead = opensf::win32::GenericRead;
    inline constexpr auto GenericWrite = opensf::win32::GenericWrite;
    inline constexpr auto GenericExecute = opensf::win32::GenericExecute;
    inline constexpr auto FileGenericRead = opensf::win32::FileGenericRead;
    inline constexpr auto FileAllAccess = opensf::win32::FileAllAccess;
    inline constexpr auto ControlCError = ERROR_CONTROL_C_EXIT;
    inline constexpr auto ControlCStatus = STATUS_CONTROL_C_EXIT;
    inline constexpr auto Synchronize = opensf::win32::Synchronize;
    inline constexpr int DirectoryLink = 0x1;
    inline constexpr auto GroupDomainId = opensf::win32::GroupDomainId;
    inline constexpr auto UserDomainId = opensf::win32::UserDomainId;
    inline constexpr auto Infinite = INFINITE;
    inline constexpr auto ProcessQueryInformation = 0x0400;
    inline constexpr auto ProcessQueryLimitedInformation = opensf::win32::ProcessQueryLimitedInformation;
    inline constexpr auto UserIdIndex = opensf::win32::UserIdIndex;
    inline constexpr auto ErrorInvalidParameter = ERROR_INVALID_PARAMETER;
    inline constexpr auto ErrorRetry = ERROR_RETRY;
    inline constexpr auto ErrorFileNotFound = ERROR_FILE_NOT_FOUND;
    inline constexpr auto ErrorPathNotFound = ERROR_PATH_NOT_FOUND;
    inline constexpr auto ErrorInvalidName = ERROR_INVALID_NAME;
    inline constexpr int DetachedProcess = 0x00000008;
}
