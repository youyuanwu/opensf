module;

#include "../common/AsyncCallback.h"
#include "Hosting2/InProcessHostTypes.h"
#include "Hosting2/ActivationContextTypes.h"
#include "Hosting2/CodePackageActivationId.h"
#include "Hosting2/SingleCodePackageApplicationHost.h"
#include "Hosting2/NonActivatedApplicationHost.h"
#include "Hosting2/ServiceFactoryRegistrationTable.h"
#include "Hosting2/ServiceFactoryManager.h"
#include "Hosting2/ComFabricRuntime.h"
#include "Common/Threadpool.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"

export module opensf.hosting.hosts;

// Keep the host owners and the trace writers visible during delayed template parsing.
template std::weak_ptr<Common::ComponentRoot> & std::weak_ptr<Common::ComponentRoot>::operator=(
    std::shared_ptr<Common::ComponentRoot> const &) noexcept;
template std::weak_ptr<Common::AsyncOperation> & std::weak_ptr<Common::AsyncOperation>::operator=(
    Common::AsyncOperationSPtr const &) noexcept;
template Hosting2::ApplicationHostSPtr & Hosting2::ApplicationHostSPtr::operator=(
    std::shared_ptr<Hosting2::NonActivatedApplicationHost> &&);
template Hosting2::HostingSubsystemHolder::RootedObjectHolder(Hosting2::HostingSubsystemHolder const &);
using GuestActivationManager = Common::ComPointer<Hosting2::ComGuestServiceCodePackageActivationManager>;
template GuestActivationManager const & GuestActivationManager::operator=(GuestActivationManager &&) noexcept;
template Common::ComPointer<IFabricProcessExitHandler>::ComPointer(
    Common::ComPointer<IFabricProcessExitHandler> const &) noexcept;
template Common::ComPointer<IFabricProcessExitHandler>::ComPointer(
    Common::ComPointer<IFabricProcessExitHandler> &&) noexcept;
template void Common::ComPointer<Hosting2::IGuestServiceInstance>::SetAndAddRef(
    Hosting2::IGuestServiceInstance *) noexcept;
template void Common::TraceNoise(Common::TraceTaskCodes::Enum, Common::StringLiteral,
    std::wstring const &, Common::StringLiteral const &, std::wstring const &);
template void Common::TextTraceWriter::operator()(
    Common::StringLiteral, Common::StringLiteral, std::wstring const &) const;
template void Common::TextLevelTraceWriter::operator()(
    Common::LogLevel::Enum, Common::StringLiteral, Common::StringLiteral const &,
    std::wstring const &, Common::ErrorCode const &) const;

export using ::KtlSystem;
export using ::IFabricCodePackageActivator;
export using ::IFabricProcessExitHandler;

export namespace Common
{
    using ::Common::ComPointer;
    using ::Common::FabricComponentState;
    using ::Common::PCCertContext;
    using ::Common::Threadpool;
}

export namespace ServiceModel
{
    using ::ServiceModel::EndpointDescription;
    using ::ServiceModel::SystemServiceApplicationNameHelper;
}

export namespace Hosting2::ApplicationHostType
{
    using ::Hosting2::ApplicationHostType::NonActivated;
}

export namespace Hosting2
{
    using ::Hosting2::ApplicationHost;
    using ::Hosting2::ApplicationHostCodePackageActivatorSPtr;
    using ::Hosting2::ApplicationHostContext;
    using ::Hosting2::ApplicationHostSPtr;
    using ::Hosting2::CodePackageActivationContext;
    using ::Hosting2::CodePackageActivationContextSPtr;
    using ::Hosting2::CodePackageActivationId;
    using ::Hosting2::CodePackageContext;
    using ::Hosting2::CodePackageEventDescription;
    using ::Hosting2::ComGuestServiceCodePackageActivationManager;
    using ::Hosting2::FabricNodeContextSPtr;
    using ::Hosting2::FabricRuntimeContext;
    using ::Hosting2::FabricRuntimeContextUPtr;
    using ::Hosting2::FabricRuntimeImpl;
    using ::Hosting2::FabricRuntimeImplSPtr;
    using ::Hosting2::GuestServiceTypeHost;
    using ::Hosting2::GuestServiceTypeInfo;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::HostingSubsystemHolder;
    using ::Hosting2::InProcessApplicationHost;
    using ::Hosting2::InProcessApplicationHostSPtr;
    using ::Hosting2::NonActivatedApplicationHost;
    using ::Hosting2::ServiceFactoryManager;
    using ::Hosting2::SingleCodePackageApplicationHost;

    inline Common::ComPointer<ComGuestServiceCodePackageActivationManager> CreateGuestActivationManager(
        GuestServiceTypeHost & host)
    {
        return Common::make_com<ComGuestServiceCodePackageActivationManager>(host);
    }
}
