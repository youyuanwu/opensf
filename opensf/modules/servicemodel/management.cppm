module;

#include "../common/AsyncCallback.h"
#include "Common/EnumJsonSerializer.h"
#include "Common/FabricSerialization.h"
#include "Common/Global.h"
#include "Common/ISizeEstimator.h"
#include "Common/JsonReaderHelper.h"
#include "Common/JsonWriter.h"
#include "Common/NamingUri.h"
#include "Common/ScopedHeap.h"
#include "Common/StringCollection.h"
#include "Common/TextTraceComponent.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/FabricClientSettings.h"
#include "Common/CommonConfig.h"
#include "Common/FormatHandler.h"
#include "Common/XmlWriter.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/Claim.h"
#include "ServiceModel/ClaimsCollection.h"
#include "ServiceModel/TokenValidationServiceMetadata.h"
#include "ServiceModel/ServiceTypeHealthPolicy.h"
#include "ServiceModel/ApplicationHealthPolicy.h"
#include "ServiceModel/ApplicationHealthPolicyMap.h"
#include "ServiceModel/management/TokenValidationService/TokenValidationMessage.h"
#include "ServiceModel/management/UpgradeOrchestrationService/StartUpgradeDescription.h"
#include "ServiceModel/management/UpgradeOrchestrationService/OrchestrationUpgradeState.h"
#include "ServiceModel/management/UpgradeOrchestrationService/OrchestrationUpgradeProgress.h"
#include "ServiceModel/management/UpgradeOrchestrationService/UpgradeOrchestrationServiceState.h"
#include "ServiceModel/management/ResourceManager/ResourceIdentifier.h"
#include "ServiceModel/management/ResourceManager/Claim.h"
#include "ServiceModel/management/ResourceManager/ResourceMetadata.h"
#include "ServiceModel/management/CentralSecretService/ServiceModelConstants.h"
#include "ServiceModel/management/CentralSecretService/Secret.h"
#include "ServiceModel/management/CentralSecretService/SecretReference.h"
#include "ServiceModel/management/CentralSecretService/SecretsDescription.h"
#include "ServiceModel/management/CentralSecretService/SecretReferencesDescription.h"
#include "ServiceModel/management/CentralSecretService/GetSecretsDescription.h"
#include "ServiceModel/management/CentralSecretService/SecretResourceMetadata.h"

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
