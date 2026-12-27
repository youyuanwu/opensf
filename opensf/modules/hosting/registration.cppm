module;

#include "Common/FabricSerialization.h"
#include "Common/ErrorCode.h"
#include "Common/TextWriter.h"
#include "Common/VariableArgument.h"
#include "Common/EnvironmentMap.h"
#include "Common/Global.h"
#include "ServiceModel/ServicePackageVersionInstance.h"
#include "ServiceModel/hosting2/CodePackageInstanceIdentifier.h"
#include "ServiceModel/hosting2/ServiceTypeInstanceIdentifier.h"
#include "Hosting2/ApplicationHostType.h"
#include "Hosting2/ApplicationHostContext.h"
#include "Hosting2/CodePackageActivationId.h"
#include "Hosting2/CodePackageContext.h"
#include "Hosting2/FabricRuntimeContext.h"
#include "Hosting2/RuntimeRegistration.h"
#include "Hosting2/ActivateCodePackageRequest.h"
#include "Hosting2/CodePackageTerminationNotificationRequest.h"
#include "Hosting2/DeactivateCodePackageRequest.h"
#include "Hosting2/RegisterFabricRuntimeRequest.h"
#include "Hosting2/RegisterServiceTypeRequest.h"
#include "Hosting2/StartRegisterApplicationHostRequest.h"
#include "Hosting2/UpdateCodePackageContextRequest.h"

export module opensf.hosting.registration;

template void Common::TextWriter::Write<Hosting2::CodePackageContext const &>(
    Common::StringLiteral, Hosting2::CodePackageContext const &);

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
    using ::Hosting2::ActivateCodePackageRequest;
    using ::Hosting2::ApplicationHostContext;
    using ::Hosting2::CodePackageActivationId;
    using ::Hosting2::CodePackageContext;
    using ::Hosting2::CodePackageInstanceIdentifier;
    using ::Hosting2::CodePackageTerminationNotificationRequest;
    using ::Hosting2::DeactivateCodePackageRequest;
    using ::Hosting2::FabricRuntimeContext;
    using ::Hosting2::RegisterFabricRuntimeRequest;
    using ::Hosting2::RegisterServiceTypeRequest;
    using ::Hosting2::RuntimeRegistration;
    using ::Hosting2::ServiceTypeInstanceIdentifier;
    using ::Hosting2::StartRegisterApplicationHostRequest;
    using ::Hosting2::UpdateCodePackageContextRequest;
}
