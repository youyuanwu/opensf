module;

#include "Common/ComBaseImports.h"
#include "api/wrappers/FabricClientDeclarations.h"
#include "Common/ActivityId.h"
#include "../common/AsyncCallback.h"
#include "Common/ComponentRoot.h"
#include "Common/NamingUri.h"
#include "Common/ScopedHeap.h"
#include "Common/StringUtility.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceEventContext.h"
#include "Common/flags.h"
#include "ServiceModel/AccessControl/ResourceType.h"
#include "ServiceModel/AccessControl/ResourceIdentifier.h"
#include "ServiceModel/QueryArgumentMap.h"
#include "ServiceModel/RollingUpgradeMode.h"
#include "ServiceModel/reliability/failover/NodeDeactivationIntent.h"
#include "ServiceModel/reliability/failover/NodeDeactivationStatus.h"
#include "ServiceModel/reliability/failover/ServiceNotificationFilterFlags.h"
#include "ServiceModel/reliability/failover/ServiceNotificationFilter.h"
#include "Management/RepairManager/RepairTaskTypes.h"
#include "Management/RepairManager/ApproveRepairTaskMessageBody.h"
#include "Management/RepairManager/CancelRepairTaskMessageBody.h"
#include "Management/RepairManager/DeleteRepairTaskMessageBody.h"
#include "Management/RepairManager/UpdateRepairTaskHealthPolicyMessageBody.h"

export module opensf.api.client;
import std;
export import opensf.fabricclient;

export using ::IFabricComposeDeploymentUpgradeProgressResult;
export using ::IFabricGetAclResult;
export using ::IFabricGetComposeDeploymentStatusListResult;
export using ::IFabricResolvedServicePartitionResult;
export using ::IFabricSecretReferencesResult;
export using ::IFabricSecretsResult;
export using ::IFabricServiceManagementClient;
export using ::IFabricServicePartitionResolutionChangeHandler;
export using ::IInternalFabricQueryResult;
export using ::IInternalFabricQueryResult2;
export using ::IInternalFabricResolvedServicePartition;
export using ::IID_IFabricComposeDeploymentUpgradeProgressResult;
export using ::IID_IFabricGetAclResult;
export using ::IID_IFabricGetComposeDeploymentStatusListResult;
export using ::IID_IFabricResolvedServicePartitionResult;
export using ::IID_IFabricSecretReferencesResult;
export using ::IID_IFabricSecretsResult;
export using ::IID_IInternalFabricQueryResult;
export using ::IID_IInternalFabricQueryResult2;
export using ::IID_IInternalFabricResolvedServicePartition;

export namespace Common { using ::Common::ActivityId; }
export namespace Reliability { using ::Reliability::ServiceNotificationFilterSPtr; }
export namespace AccessControl { using ::AccessControl::ResourceIdentifier; }
export namespace ServiceModel::RollingUpgradeMode { using ::ServiceModel::RollingUpgradeMode::Enum; }
export namespace Reliability::NodeDeactivationIntent { using ::Reliability::NodeDeactivationIntent::Enum; }
export namespace Reliability::NodeDeactivationStatus { using ::Reliability::NodeDeactivationStatus::Enum; }

export namespace Management::RepairManager
{
    using ::Management::RepairManager::ApproveRepairTaskMessageBody;
    using ::Management::RepairManager::CancelRepairTaskMessageBody;
    using ::Management::RepairManager::DeleteRepairTaskMessageBody;
    using ::Management::RepairManager::RepairScopeIdentifierBase;
    using ::Management::RepairManager::RepairScopeIdentifierBaseSPtr;
    using ::Management::RepairManager::RepairTask;
    using ::Management::RepairManager::UpdateRepairTaskHealthPolicyMessageBody;
}

export namespace Management::RepairManager::RepairTaskState
{
    using ::Management::RepairManager::RepairTaskState::Enum;
    using ::Management::RepairManager::RepairTaskState::EnumFromString;
    using ::Management::RepairManager::RepairTaskState::EnumToString;
}

export namespace Management::RepairManager::RepairTaskResult
{
    using ::Management::RepairManager::RepairTaskResult::EnumFromString;
    using ::Management::RepairManager::RepairTaskResult::EnumToString;
}

export namespace Management::RepairManager::RepairTaskHealthCheckState
{
    using ::Management::RepairManager::RepairTaskHealthCheckState::EnumFromString;
    using ::Management::RepairManager::RepairTaskHealthCheckState::EnumToString;
}

export namespace Api
{
    using ::Api::ComFabricClient;
    using ::Api::ITentativeFabricServiceClient;
    using ::Api::LocationChangeCallbackAdapterSPtr;

    Common::ComponentRootSPtr CreateClientRoot(Common::ComPointer<IUnknown> && client)
    {
        return std::make_shared<Common::ComComponentRoot<IUnknown>>(std::move(client));
    }

    Reliability::ServiceNotificationFilterSPtr CreateNotificationFilter()
    {
        return std::make_shared<Reliability::ServiceNotificationFilter>();
    }

    void TakeQueryArguments(ServiceModel::QueryArgumentMap & destination, ServiceModel::QueryArgumentMap && source)
    {
        destination = std::move(source);
    }
}
