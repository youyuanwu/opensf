module;

#include "../common/AsyncCallback.h"
#include "ServiceModel/ManagementTypes.h"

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
    using ::Management::CentralSecretService::GetSecretsDescription;
    using ::Management::CentralSecretService::Secret;
    using ::Management::CentralSecretService::SecretReference;
    using ::Management::CentralSecretService::SecretReferencesDescription;
    using ::Management::CentralSecretService::SecretResourceMetadata;
    using ::Management::CentralSecretService::SecretsDescription;
    using ::Management::CentralSecretService::ServiceModelConstants;
}
