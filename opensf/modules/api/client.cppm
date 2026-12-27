module;

#include <FabricClient_.h>
#include "Common/ActivityId.h"
#include "../common/AsyncCallback.h"
#include "Common/ComComponentRoot.h"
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
}

export namespace Api
{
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
