module;

#include "../common/AsyncCallback.h"
#include "ServiceModel/ManagementTypes.h"
#include "ServiceModel/AccessControl/ResourceType.h"
#include "ServiceModel/management/RepairManager/RepairImpactKind.h"
#include "ServiceModel/management/RepairManager/RepairResourceIdentifierKind.h"
#include "ServiceModel/management/RepairManager/RepairTargetKind.h"
#include "ServiceModel/management/RepairManager/RepairTaskFlags.h"
#include "ServiceModel/management/RepairManager/RepairTaskHealthCheckState.h"
#include "ServiceModel/management/RepairManager/RepairTaskResult.h"
#include "ServiceModel/management/RepairManager/RepairTaskState.h"
#include "ServiceModel/management/UpgradeOrchestrationService/OrchestrationUpgradeState.h"
#include "ServiceModel/transport/ProtectionLevel.h"
#include "ServiceModel/transport/RoleMask.h"

export module opensf.servicemodel.management;

// Parse the delayed formatting overloads before importers instantiate them.
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, ServiceModel::Claim const &) const;

export namespace Common
{
    using ::Common::Guid;
    using ::Common::TimeSpan;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationHealthPolicyMap;
    using ::ServiceModel::Claim;
    using ::ServiceModel::ClaimsCollection;
    using ::ServiceModel::Constants;
    using ::ServiceModel::FabricClientSettings;
    using ::ServiceModel::TokenValidationServiceMetadata;
}

export namespace Management::TokenValidationService
{
    using ::Management::TokenValidationService::TokenValidationMessage;
}

export namespace Management::UpgradeOrchestrationService
{
    using ::Management::UpgradeOrchestrationService::OrchestrationUpgradeProgress;
    using ::Management::UpgradeOrchestrationService::StartUpgradeDescription;
    using ::Management::UpgradeOrchestrationService::UpgradeOrchestrationServiceState;
}

export namespace Management::ResourceManager
{
    using ::Management::ResourceManager::Claim;
    using ::Management::ResourceManager::ResourceIdentifier;
    using ::Management::ResourceManager::ResourceMetadata;
}

export namespace Management::CentralSecretService
{
    namespace MetadataNames
    {
        using ::Management::CentralSecretService::MetadataNames::SecretName;
        using ::Management::CentralSecretService::MetadataNames::SecretVersion;
    }

    using ::Management::CentralSecretService::GetSecretsDescription;
    using ::Management::CentralSecretService::Secret;
    using ::Management::CentralSecretService::SecretReference;
    using ::Management::CentralSecretService::SecretReferencesDescription;
    using ::Management::CentralSecretService::SecretResourceMetadata;
    using ::Management::CentralSecretService::SecretsDescription;
    using ::Management::CentralSecretService::ServiceModelConstants;
}

export namespace AccessControl::ResourceType
{
    using ::AccessControl::ResourceType::Enum;
    using enum ::AccessControl::ResourceType::Enum;
    using ::AccessControl::ResourceType::IsValid;
    using ::AccessControl::ResourceType::WriteToTextWriter;
    using ::AccessControl::ResourceType::Trace;
}

export namespace Management::RepairManager::RepairImpactKind
{
    using ::Management::RepairManager::RepairImpactKind::Enum;
    using enum ::Management::RepairManager::RepairImpactKind::Enum;
    using ::Management::RepairManager::RepairImpactKind::WriteToTextWriter;
    using ::Management::RepairManager::RepairImpactKind::FromPublicApi;
    using ::Management::RepairManager::RepairImpactKind::ToPublicApi;
    using ::Management::RepairManager::RepairImpactKind::Trace;
}

export namespace Management::RepairManager::RepairScopeIdentifierKind
{
    using ::Management::RepairManager::RepairScopeIdentifierKind::Enum;
    using enum ::Management::RepairManager::RepairScopeIdentifierKind::Enum;
    using ::Management::RepairManager::RepairScopeIdentifierKind::WriteToTextWriter;
    using ::Management::RepairManager::RepairScopeIdentifierKind::FromPublicApi;
    using ::Management::RepairManager::RepairScopeIdentifierKind::ToPublicApi;
    using ::Management::RepairManager::RepairScopeIdentifierKind::Trace;
}

export namespace Management::RepairManager::RepairTargetKind
{
    using ::Management::RepairManager::RepairTargetKind::Enum;
    using enum ::Management::RepairManager::RepairTargetKind::Enum;
    using ::Management::RepairManager::RepairTargetKind::WriteToTextWriter;
    using ::Management::RepairManager::RepairTargetKind::FromPublicApi;
    using ::Management::RepairManager::RepairTargetKind::ToPublicApi;
    using ::Management::RepairManager::RepairTargetKind::Trace;
}

export namespace Management::RepairManager::RepairTaskFlags
{
    using ::Management::RepairManager::RepairTaskFlags::Enum;
    using enum ::Management::RepairManager::RepairTaskFlags::Enum;
    using ::Management::RepairManager::RepairTaskFlags::WriteToTextWriter;
    using ::Management::RepairManager::RepairTaskFlags::FromPublicApi;
    using ::Management::RepairManager::RepairTaskFlags::ToPublicApi;
    using ::Management::RepairManager::RepairTaskFlags::operator|;
    using ::Management::RepairManager::RepairTaskFlags::operator|=;
    using ::Management::RepairManager::RepairTaskFlags::operator&;
    using ::Management::RepairManager::RepairTaskFlags::operator&=;
    using ::Management::RepairManager::RepairTaskFlags::operator~;
    using ::Management::RepairManager::RepairTaskFlags::Trace;
}

export namespace Management::RepairManager::RepairTaskHealthCheckState
{
    using ::Management::RepairManager::RepairTaskHealthCheckState::Enum;
    using enum ::Management::RepairManager::RepairTaskHealthCheckState::Enum;
    using ::Management::RepairManager::RepairTaskHealthCheckState::WriteToTextWriter;
    using ::Management::RepairManager::RepairTaskHealthCheckState::FromPublicApi;
    using ::Management::RepairManager::RepairTaskHealthCheckState::ToPublicApi;
    using ::Management::RepairManager::RepairTaskHealthCheckState::Trace;
}

export namespace Management::RepairManager::RepairTaskResult
{
    using ::Management::RepairManager::RepairTaskResult::Enum;
    using enum ::Management::RepairManager::RepairTaskResult::Enum;
    using ::Management::RepairManager::RepairTaskResult::WriteToTextWriter;
    using ::Management::RepairManager::RepairTaskResult::FromPublicApi;
    using ::Management::RepairManager::RepairTaskResult::ToPublicApi;
    using ::Management::RepairManager::RepairTaskResult::operator|;
    using ::Management::RepairManager::RepairTaskResult::operator|=;
    using ::Management::RepairManager::RepairTaskResult::operator&;
    using ::Management::RepairManager::RepairTaskResult::operator&=;
    using ::Management::RepairManager::RepairTaskResult::operator~;
    using ::Management::RepairManager::RepairTaskResult::Trace;
}

export namespace Management::RepairManager::RepairTaskState
{
    using ::Management::RepairManager::RepairTaskState::Enum;
    using enum ::Management::RepairManager::RepairTaskState::Enum;
    using ::Management::RepairManager::RepairTaskState::WriteToTextWriter;
    using ::Management::RepairManager::RepairTaskState::FromPublicApi;
    using ::Management::RepairManager::RepairTaskState::ToPublicApi;
    using ::Management::RepairManager::RepairTaskState::TryParseValue;
    using ::Management::RepairManager::RepairTaskState::ParseStateMask;
    using ::Management::RepairManager::RepairTaskState::operator|;
    using ::Management::RepairManager::RepairTaskState::operator|=;
    using ::Management::RepairManager::RepairTaskState::operator&;
    using ::Management::RepairManager::RepairTaskState::operator&=;
    using ::Management::RepairManager::RepairTaskState::operator~;
    using ::Management::RepairManager::RepairTaskState::Trace;
}

export namespace Management::UpgradeOrchestrationService::OrchestrationUpgradeState
{
    using ::Management::UpgradeOrchestrationService::OrchestrationUpgradeState::Enum;
    using enum ::Management::UpgradeOrchestrationService::OrchestrationUpgradeState::Enum;
    using ::Management::UpgradeOrchestrationService::OrchestrationUpgradeState::WriteToTextWriter;
    using ::Management::UpgradeOrchestrationService::OrchestrationUpgradeState::FromPublicApi;
    using ::Management::UpgradeOrchestrationService::OrchestrationUpgradeState::ToPublicApi;
}

export namespace Transport::ProtectionLevel
{
    using ::Transport::ProtectionLevel::Enum;
    using enum ::Transport::ProtectionLevel::Enum;
    using ::Transport::ProtectionLevel::Parse;
    using ::Transport::ProtectionLevel::FromPublic;
    using ::Transport::ProtectionLevel::ToPublic;
    using ::Transport::ProtectionLevel::WriteToTextWriter;
}

export namespace Transport::RoleMask
{
    using ::Transport::RoleMask::Enum;
    using enum ::Transport::RoleMask::Enum;
    using ::Transport::RoleMask::WriteToTextWriter;
    using ::Transport::RoleMask::TryParse;
    using ::Transport::RoleMask::EnumToString;
}
