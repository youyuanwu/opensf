module;

#include <cstdint>
#include "Hosting2/NodeServiceTypes.h"
#include "Common/ComImports.h"
#include "Hosting2/InProcessHostTypes.h"
#include "Hosting2/ApplicationHostManagerTypes.h"
#include "Hosting2/ActivationContextTypes.h"
#include "Hosting2/CodePackageActivationId.h"
#include "Hosting2/ApplicationHostCodePackageOperationRequest.h"
#include "Hosting2/ApplicationHostCodePackageOperationReply.h"
#include "Hosting2/ActivateCodePackageRequest.h"
#include "Hosting2/ActivateCodePackageReply.h"
#include "Hosting2/DeactivateCodePackageRequest.h"
#include "Hosting2/DeactivateCodePackageReply.h"
#include "Hosting2/CodePackageTerminationNotificationRequest.h"
#include "Hosting2/ComCodePackageActivationContext.h"
#include "Hosting2/ComApplicationHostCodePackageActivator.h"
#include "Hosting2/ApplicationHostContainer.h"
#include "Hosting2/GuestServiceTypeHostManager.h"
#include "Hosting2/ComProxyCodePackageHost.h"
#include "Hosting2/ComProxyStatefulServiceFactory.h"
#include "Hosting2/ComProxyStatelessServiceFactory.h"
#include "Hosting2/MultiCodePackageApplicationHost.h"
#include "Hosting2/SingleCodePackageApplicationHost.h"
#include "Hosting2/NonActivatedApplicationHost.h"
#include "Hosting2/HostRegistrationMessages.h"
#include "Hosting2/LeaseMonitor.h"
#include "Hosting2/LeaseReply.h"
#include "Hosting2/UpdateCodePackageContextRequest.h"
#include "Hosting2/UpdateCodePackageContextReply.h"
#include "Hosting2/CodePackageEventNotificationRequest.h"
#include "Hosting2/CodePackageEventNotificationReply.h"
#include "Hosting2/ServiceFactoryRegistration.h"
#include "Hosting2/ServiceFactoryRegistrationTable.h"
#include "Hosting2/ServiceFactoryManager.h"
#include "Hosting2/ComFabricRuntime.h"
#include "Hosting2/IRuntimeSharingHelper.h"
#include "Hosting2/RuntimeSharingHelper.h"

export module opensf.hosting.hosts;
import std;
import opensf.win32.records;
import opensf.win32.security;

export using ::KtlSystem;
export using ::IID_IFabricCodePackageActivator;
export using ::IFabricCodePackageActivationContext;
export using ::IFabricCodePackageActivator;
export using ::IFabricCodePackageEventHandler;
export using ::IFabricCodePackageHost;
export using ::IFabricProcessExitHandler;
export using ::IFabricRuntime;
export using ::IFabricStatefulServiceFactory;
export using ::IFabricStatelessServiceFactory;
export using ::IID_IFabricCodePackageActivationContext;
export using ::IID_IFabricRuntime;

export namespace Common
{
    using ::Common::ActivityDescription;
    using ::Common::ActivityId;
    namespace ActivityType { using ::Common::ActivityType::Enum; }
    using ::Common::AsyncOperationWaiter;
    using ::Common::AsyncFabricComponent;
    using ::Common::BufferedSid;
    using ::Common::CertContextUPtr;
    using ::Common::ComPointer;
    using ::Common::CommonConfig;
    using ::Common::ConfigSettings;
    using ::Common::CryptoUtility;
    using ::Common::Environment;
    using ::Common::FabricComponentState;
    using ::Common::FabricNodeConfig;
    using ::Common::FabricNodeConfigSPtr;
    using ::Common::GetSFDefaultKtlSystem;
    using ::Common::IPPrefix;
    using ::Common::LargeInteger;
    namespace IpUtility
    {
        using ::Common::IpUtility::GetFirstNonLoopbackAddress;
        using ::Common::IpUtility::GetIpAddressesPerAdapter;
    }
    using ::Common::Path;
    using ::Common::PCCertContext;
    using ::Common::RootedObjectHolder;
    using ::Common::SecurityConfig;
    using ::Common::SidSPtr;
    using ::Common::StringCollection;
    using ::Common::Threadpool;
    using ::Common::Timer;
    using ::Common::TimerSPtr;
    using ::Common::TraceSession;
}

export namespace Client
{
    using ::Client::IpcHealthReportingClient;
    using ::Client::IpcHealthReportingClientSPtr;
}

export namespace Federation { using ::Federation::FederationConfig; }
export namespace LeaseWrapper { using ::LeaseWrapper::LeaseAgent; }
export namespace ktl { using ::ktl::CancellationToken; }
export namespace Data::Log { using ::Data::Log::LogManager; }

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::ReplicatorFactoryConstructorParameters;
    using ::Reliability::ReplicationComponent::ReplicatorFactoryFactory;
}

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgentProxyConstructorParameters;
    using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgentProxyFactory;
}

export namespace TxnReplicator
{
    using ::TxnReplicator::TransactionalReplicatorFactoryConstructorParameters;
    using ::TxnReplicator::TransactionalReplicatorFactoryFactory;
}

export namespace Transport
{
    using ::Transport::ActionHeader;
    using ::Transport::ActorHeader;
    using ::Transport::IpcClient;
    using ::Transport::IpcReceiverContextUPtr;
    using ::Transport::Message;
    using ::Transport::MessageUPtr;
    using ::Transport::SecuritySettings;
    using ::Transport::UnreliableTransportConfig;
    namespace Actor
    {
        using ::Transport::Actor::ApplicationHost;
        using ::Transport::Actor::ApplicationHostManager;
        using ::Transport::Actor::FabricRuntimeManager;
        using ::Transport::Actor::Hosting;
        using ::Transport::Actor::RA;
    }
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::ApplicationPackageDescription;
    using ::ServiceModel::CodePackageDescription;
    using ::ServiceModel::ConfigPackageDescription;
    using ::ServiceModel::DataPackageDescription;
    using ::ServiceModel::DigestedCodePackageDescription;
    using ::ServiceModel::DigestedConfigPackageDescription;
    using ::ServiceModel::DigestedDataPackageDescription;
    using ::ServiceModel::EndpointDescription;
    using ::ServiceModel::HealthInformation;
    using ::ServiceModel::HealthReport;
    using ::ServiceModel::HealthReportSendOptions;
    using ::ServiceModel::HealthReportSendOptionsUPtr;
    using ::ServiceModel::Parser;
    using ::ServiceModel::PrincipalsDescription;
    using ::ServiceModel::RolloutVersion;
    using ::ServiceModel::ServiceGroupTypeDescription;
    using ::ServiceModel::ServiceManifestDescription;
    using ::ServiceModel::ServicePackageActivationContext;
    using ::ServiceModel::ServicePackageDescription;
    using ::ServiceModel::ServiceTypeDescription;
    using ::ServiceModel::ServiceTypeIdentifier;
    using ::ServiceModel::StringList;
    using ::ServiceModel::SystemServiceApplicationNameHelper;
}

export namespace Hosting2::ApplicationHostType
{
    using ::Hosting2::ApplicationHostType::Activated_MultiCodePackage;
    using ::Hosting2::ApplicationHostType::Activated_SingleCodePackage;
    using ::Hosting2::ApplicationHostType::NonActivated;
}

export namespace Hosting2::CodePackageEventType
{
    using ::Hosting2::CodePackageEventType::Started;
    using ::Hosting2::CodePackageEventType::Stopped;
    using ::Hosting2::CodePackageEventType::Terminated;
}

export namespace Hosting2::ApplicationHostCodePackageOperationType
{
    using ::Hosting2::ApplicationHostCodePackageOperationType::Enum;
    using enum ::Hosting2::ApplicationHostCodePackageOperationType::Enum;
}

export namespace Hosting2
{
    using ::Hosting2::ActivateCodePackageReply;
    using ::Hosting2::ActivateCodePackageRequest;
    using ::Hosting2::ApplicationHost;
    using ::Hosting2::ApplicationHostCodePackageActivator;
    using ::Hosting2::ApplicationHostCodePackageActivatorSPtr;
    using ::Hosting2::ApplicationHostCodePackageOperationReply;
    using ::Hosting2::ApplicationHostCodePackageOperationRequest;
    using ::Hosting2::ApplicationHostContainer;
    using ::Hosting2::ApplicationHostContext;
    using ::Hosting2::ApplicationHostManagerUPtr;
    using ::Hosting2::ApplicationHostSPtr;
    using ::Hosting2::CodePackageActivationContext;
    using ::Hosting2::CodePackageActivationContextSPtr;
    using ::Hosting2::CodePackageActivationId;
    using ::Hosting2::CodePackageContext;
    using ::Hosting2::CodePackageEventDescription;
    using ::Hosting2::CodePackageEventNotificationReply;
    using ::Hosting2::CodePackageEventNotificationRequest;
    using ::Hosting2::CodePackageEventProperties;
    using ::Hosting2::CodePackageEventTracker;
    using ::Hosting2::CodePackageInstanceIdentifier;
    using ::Hosting2::CodePackageTerminationNotificationRequest;
    using ::Hosting2::ComApplicationHostCodePackageActivator;
    using ::Hosting2::ComCodePackageActivationContext;
    using ::Hosting2::ComFabricRuntime;
    using ::Hosting2::ComGuestServiceCodePackageActivationManager;
    using ::Hosting2::ComProxyStatefulServiceFactory;
    using ::Hosting2::ComProxyStatefulServiceFactorySPtr;
    using ::Hosting2::ComProxyStatelessServiceFactory;
    using ::Hosting2::ComProxyStatelessServiceFactorySPtr;
    using ::Hosting2::DeactivateCodePackageReply;
    using ::Hosting2::DeactivateCodePackageRequest;
    using ::Hosting2::FabricNodeContext;
    using ::Hosting2::FabricNodeContextSPtr;
    using ::Hosting2::FabricRuntimeContext;
    using ::Hosting2::FabricRuntimeContextUPtr;
    using ::Hosting2::FabricRuntimeImpl;
    using ::Hosting2::FabricRuntimeImplSPtr;
    using ::Hosting2::FinishRegisterApplicationHostReply;
    using ::Hosting2::FinishRegisterApplicationHostRequest;
    using ::Hosting2::GetFabricProcessSidReply;
    using ::Hosting2::GuestServiceTypeHost;
    using ::Hosting2::GuestServiceTypeHostManager;
    using ::Hosting2::GuestServiceTypeHostSPtr;
    using ::Hosting2::GuestServiceTypeInfo;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::HostingSubsystem;
    using ::Hosting2::HostingSubsystemHolder;
    using ::Hosting2::InProcessApplicationHost;
    using ::Hosting2::InProcessApplicationHostSPtr;
    using ::Hosting2::IRuntimeSharingHelperUPtr;
    using ::Hosting2::ITentativeApplicationHostCodePackageActivator;
    using ::Hosting2::ITentativeCodePackageActivationContext;
    using ::Hosting2::InvalidateLeaseReplyBody;
    using ::Hosting2::LeaseMonitor;
    using ::Hosting2::LeaseReply;
    using ::Hosting2::MultiCodePackageApplicationHost;
    using ::Hosting2::NodeHostProcessClosedEventArgs;
    using ::Hosting2::NodeHostProcessClosedEventHandler;
    using ::Hosting2::NodeHostProcessClosedEventHHandler;
    using ::Hosting2::NonActivatedApplicationHost;
    using ::Hosting2::PackageChangeHandler;
    using ::Hosting2::RegisterFabricRuntimeReply;
    using ::Hosting2::RegisterFabricRuntimeRequest;
    using ::Hosting2::RegisterServiceTypeReply;
    using ::Hosting2::RegisterServiceTypeRequest;
    using ::Hosting2::RuntimeSharingHelper;
    using ::Hosting2::RuntimeSharingHelperConstructorParameters;
    using ::Hosting2::RuntimeSharingHelperFactory;
    using ::Hosting2::ServiceFactoryManager;
    using ::Hosting2::ServiceFactoryRegistration;
    using ::Hosting2::ServiceFactoryRegistrationSPtr;
    using ::Hosting2::ServiceFactoryRegistrationTable;
    using ::Hosting2::ServicePackageInstanceIdentifier;
    using ::Hosting2::ServiceTypeInstanceIdentifier;
    using ::Hosting2::SingleCodePackageApplicationHost;
    using ::Hosting2::StartRegisterApplicationHostReply;
    using ::Hosting2::StartRegisterApplicationHostRequest;
    using ::Hosting2::UnregisterApplicationHostReply;
    using ::Hosting2::UnregisterApplicationHostRequest;
    using ::Hosting2::UnregisterFabricRuntimeReply;
    using ::Hosting2::UnregisterFabricRuntimeRequest;
    using ::Hosting2::UpdateCodePackageContextReply;
    using ::Hosting2::UpdateCodePackageContextRequest;

    using NodeLeaseHandle = ::HANDLE;

    inline bool IsValidLeaseHandle(NodeLeaseHandle handle)
    {
        return handle != nullptr && handle != opensf::win32::InvalidHandleValue;
    }

    inline Common::ErrorCode GrantProcessSynchronization(Common::SidSPtr const & sid)
    {
        return Common::SecurityUtility::UpdateProcessAcl(
            Common::ProcessHandle(reinterpret_cast<HANDLE>(static_cast<std::intptr_t>(::getpid())), false),
            sid, opensf::win32::Synchronize);
    }

    inline KtlSystem * CreateHostKtlSystem()
    {
        KGuid id;
        id.CreateNew();
        return new KtlSystemBase(id);
    }

    inline void DestroyHostKtlSystem(KtlSystem * system)
    {
        delete static_cast<KtlSystemBase *>(system);
    }

    inline bool TryGetContainerNetworkingMode(std::wstring & mode)
    {
        return Common::Environment::GetEnvironmentVariableW(
            Common::ContainerEnvironment::ContainerNetworkingModeEnvironmentVariable, mode, Common::NOTHROW());
    }

    inline Common::ComPointer<ComGuestServiceCodePackageActivationManager> CreateGuestActivationManager(
        GuestServiceTypeHost & host)
    {
        return Common::make_com<ComGuestServiceCodePackageActivationManager>(host);
    }
}
