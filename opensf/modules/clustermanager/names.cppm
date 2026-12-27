module;

#include "Common/FabricSerialization.h"
#include "Common/Global.h"
#include "Common/NamingUri.h"
#include "Common/StringUtility.h"
#include "Management/ClusterManager/Constants.h"
#include "Management/ClusterManager/TypeSafeString.h"
#include "Management/ClusterManager/ServiceModelApplicationId.h"
#include "Management/ClusterManager/ServiceModelPackageName.h"
#include "Management/ClusterManager/ServiceModelTypeName.h"
#include "Management/ClusterManager/ServiceModelServiceName.h"
#include "Management/ClusterManager/ServiceModelServiceNameEx.h"
#include "Management/ClusterManager/ServiceModelVersion.h"

export module opensf.clustermanager.names;

export namespace Management::ClusterManager
{
    using ::Management::ClusterManager::Constants;
    using ::Management::ClusterManager::TypeSafeString;
    using ::Management::ClusterManager::ServiceModelApplicationId;
    using ::Management::ClusterManager::ServiceModelPackageName;
    using ::Management::ClusterManager::ServiceModelTypeName;
    using ::Management::ClusterManager::ServiceModelServiceName;
    using ::Management::ClusterManager::ServiceModelServiceNameEx;
    using ::Management::ClusterManager::ServiceModelVersion;
}
