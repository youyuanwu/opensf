module;

#include "Common/FabricSerialization.h"
#include "Common/ErrorCode.h"
#include "Common/TextWriter.h"
#include "Common/VariableArgument.h"
#include "Common/EnvironmentMap.h"
#include "Common/Global.h"
#include "../common/AsyncCallback.h"
#include "Common/EnumTrace.h"
#include "Common/ProcessWait.h"
#include "Common/RootedObject.h"
#include "Common/Timer.h"
#include "Common/Threadpool.h"
#include "ServiceModel/DllHostIsolationPolicyType.h"
// ProcessDescription supplies the wchar_t array serializer for the environment block.
#include "ServiceModel/hosting2/HostingTypes.h"
#include "Hosting2/HostingPointers.h"
#include "Hosting2/Hosting.RuntimePointers.h"
#include "Hosting2/ApplicationHostType.h"
#include "Hosting2/ApplicationHostContext.h"
#include "Hosting2/ApplicationHostIsolationContext.h"
#include "Hosting2/ApplicationHostRegistrationStatus.h"
#include "Hosting2/ApplicationHostRegistration.h"
#include "Hosting2/ApplicationHostRegistrationTable.h"
#include "Hosting2/CodePackageActivationId.h"
#include "Hosting2/CodePackageContext.h"
#include "Hosting2/ApplicationHostCodePackageOperationRequest.h"
#include "Hosting2/FabricRuntimeContext.h"
#include "Hosting2/RuntimeRegistration.h"
#include "Hosting2/RuntimeRegistrationTable.h"
#include "Hosting2/ServiceFactoryRegistration.h"
#include "Hosting2/ServiceFactoryRegistrationTable.h"
#include "Hosting2/ServicePackageContext.h"
#include "Hosting2/ServiceTypeStatus.h"
#include "Hosting2/ServiceTypeState.h"
#include "Hosting2/ActivateCodePackageRequest.h"
#include "Hosting2/CodePackageTerminationNotificationRequest.h"
#include "Hosting2/DeactivateCodePackageRequest.h"
#include "Hosting2/RegisterFabricRuntimeRequest.h"
#include "Hosting2/RegisterServiceTypeRequest.h"
#include "Hosting2/StartRegisterApplicationHostRequest.h"
#include "Hosting2/UpdateCodePackageContextRequest.h"
#include "ktllogger/SharedLogSettingsTypes.h"
#include "Hosting2/StartRegisterApplicationHostReply.h"

export module opensf.hosting.registration;

template void Common::TextWriter::Write<Hosting2::CodePackageContext const &>(
    Common::StringLiteral, Hosting2::CodePackageContext const &);
template void Common::TextWriter::WriteLine<std::wstring const &, std::wstring const &>(
    Common::StringLiteral, std::wstring const &, std::wstring const &);
template std::weak_ptr<Common::AsyncOperation> & std::weak_ptr<Common::AsyncOperation>::operator=(
    Common::AsyncOperationSPtr const &) noexcept;

export namespace Common
{
    using ::Common::ComponentRoot;
    using ::Common::ProcessWaitSPtr;
    using ::Common::RootedObject;
    using ::Common::Threadpool;
    using ::Common::TimerSPtr;
}

export namespace KtlLogger
{
    using ::KtlLogger::SharedLogSettings;
    using ::KtlLogger::SharedLogSettingsSPtr;
}

export namespace Hosting2::ApplicationHostCodePackageOperationType
{
    using ::Hosting2::ApplicationHostCodePackageOperationType::Enum;
    using enum ::Hosting2::ApplicationHostCodePackageOperationType::Enum;
    using ::Hosting2::ApplicationHostCodePackageOperationType::Trace;
    using ::Hosting2::ApplicationHostCodePackageOperationType::WriteToTextWriter;
}

export namespace Hosting2::ApplicationHostRegistrationStatus
{
    using ::Hosting2::ApplicationHostRegistrationStatus::Enum;
    using enum ::Hosting2::ApplicationHostRegistrationStatus::Enum;
}

export namespace Hosting2::ServiceTypeStatus
{
    using ::Hosting2::ServiceTypeStatus::Enum;
    using enum ::Hosting2::ServiceTypeStatus::Enum;
    using ::Hosting2::ServiceTypeStatus::WriteToTextWriter;
    using ::Hosting2::ServiceTypeStatus::ToString;
    using ::Hosting2::ServiceTypeStatus::ToPublicRegistrationStatus;
}

export namespace Hosting2::ApplicationHostType
{
    using ::Hosting2::ApplicationHostType::Enum;
    using enum ::Hosting2::ApplicationHostType::Enum;
    using ::Hosting2::ApplicationHostType::WriteToTextWriter;
    using ::Hosting2::ApplicationHostType::ToString;
    using ::Hosting2::ApplicationHostType::FromString;
}

export namespace Hosting2
{
    using NodeLeaseHandle = ::HANDLE;
    using ::Hosting2::ActivateCodePackageRequest;
    using ::Hosting2::ApplicationEnvironmentContextSPtr;
    using ::Hosting2::ApplicationHostCodePackageOperationRequest;
    using ::Hosting2::ApplicationHostContext;
    using ::Hosting2::ApplicationHostIsolationContext;
    using ::Hosting2::ApplicationHostRegistration;
    using ::Hosting2::ApplicationHostRegistrationSPtr;
    using ::Hosting2::ApplicationHostRegistrationTable;
    using ::Hosting2::CodePackageActivationId;
    using ::Hosting2::CodePackageContext;
    using ::Hosting2::CodePackageInstanceIdentifier;
    using ::Hosting2::CodePackageTerminationNotificationRequest;
    using ::Hosting2::ComProxyStatefulServiceFactorySPtr;
    using ::Hosting2::ComProxyStatelessServiceFactorySPtr;
    using ::Hosting2::DeactivateCodePackageRequest;
    using ::Hosting2::FabricRuntimeContext;
    using ::Hosting2::RegisterFabricRuntimeRequest;
    using ::Hosting2::RegisterServiceTypeRequest;
    using ::Hosting2::RuntimeRegistration;
    using ::Hosting2::RuntimeRegistrationSPtr;
    using ::Hosting2::RuntimeRegistrationTable;
    using ::Hosting2::ServiceFactoryRegistration;
    using ::Hosting2::ServiceFactoryRegistrationSPtr;
    using ::Hosting2::ServiceFactoryRegistrationTable;
    using ::Hosting2::ServicePackageInstanceContext;
    using ::Hosting2::ServiceTypeInstanceIdentifier;
    using ::Hosting2::ServiceTypeState;
    using ::Hosting2::StartRegisterApplicationHostReply;
    using ::Hosting2::StartRegisterApplicationHostRequest;
    using ::Hosting2::UpdateCodePackageContextRequest;
}
