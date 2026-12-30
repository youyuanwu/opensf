#pragma once

#ifdef OPENSF_IMPORT_FABRIC_TYPES
#include "Common/ComContracts.h"
import opensf.fabricupgradeorchestrationservice.internal;
#else
#include <FabricUpgradeOrchestrationService_.h>
#endif
#include "Management/Common/ServiceAgentTypes.h"
#include "ServiceModel/ManagementTypes.h"
#include "client/ClientServerTransport/SystemMessageTypes.h"
#include "api/definitions/IUpgradeOrchestrationService.h"
#include "api/definitions/IUpgradeOrchestrationServiceAgent.h"
#include "api/definitions/IUpgradeOrchestrationServiceAgentFactory.h"
#include "Constants.h"
#include "UpgradeOrchestrationServiceConfig.h"
#include "UpgradeOrchestrationServiceAgentFactory.h"
#include "UpgradeOrchestrationServiceAgent.h"
#include "UpgradeOrchestrationServiceMessage.h"
