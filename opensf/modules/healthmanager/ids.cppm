module;

#include "ServiceModel/PublicFabricTypes.h"
#include "Common/FabricSerialization.h"
#include "Common/Guid.h"
#include "Common/LargeInteger.h"
#include "Management/healthmanager/HealthManagerPointers.h"
#include "Management/healthmanager/ReplicaHealthId.h"
#include "Management/healthmanager/ServiceHealthId.h"
#include "Management/healthmanager/ApplicationHealthId.h"
#include "Management/healthmanager/DeployedApplicationHealthId.h"
#include "Management/healthmanager/DeployedServicePackageHealthId.h"

export module opensf.healthmanager.ids;

export namespace Management::HealthManager
{
    using ::Management::HealthManager::ApplicationHealthId;
    using ::Management::HealthManager::DeployedApplicationHealthId;
    using ::Management::HealthManager::DeployedServicePackageHealthId;
    using ::Management::HealthManager::NodeHealthId;
    using ::Management::HealthManager::PartitionHealthId;
    using ::Management::HealthManager::ReplicaHealthId;
    using ::Management::HealthManager::ServiceHealthId;
}
