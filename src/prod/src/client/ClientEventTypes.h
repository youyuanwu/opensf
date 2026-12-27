#pragma once

#include "ConnectionTypes.h"
#include "Common/FabricVersion.h"
#include "Common/TraceEventWriter.h"
#include "ServiceModel/AccessControl/SecurityPrincipal.h"
#include "ServiceModel/AccessControl/FabricAcl.h"
#include "ServiceModel/DeleteApplicationDescription.h"
#include "ServiceModel/DeleteSingleInstanceDeploymentDescription.h"
#include "ServiceModel/QueryArgumentMap.h"
#include "ServiceModel/management/clustermanager/NodeTask.h"
#include "ServiceModel/management/clustermanager/NodeTaskDescription.h"
#include "ServiceModel/management/clustermanager/TaskInstance.h"
#include "ServiceModel/management/clustermanager/InfrastructureTaskDescription.h"
#include "Management/RepairManager/RepairTaskTypes.h"
#include "api/definitions/InterfacePointers.h"
namespace ServiceModel { class ServiceFromTemplateDescription; }

#include "api/definitions/IServiceManagementClient.h"
#include "ServiceAddressTrackerCallbacks.h"
#include "ClientEventSource.h"
