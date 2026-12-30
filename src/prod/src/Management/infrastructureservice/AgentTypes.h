#pragma once

#ifdef OPENSF_IMPORT_FABRIC_TYPES
#include "Common/ComContracts.h"
import opensf.fabricinfrastructureservice.internal;
#else
#include <FabricInfrastructureService_.h>
#endif
#include "Management/Common/ServiceAgentTypes.h"
#include "query/HandlerTypes.h"
#include "client/ClientServerTransport/SystemMessageTypes.h"
#include "client/ClientServerTransport/ClusterMessageTypes.h"
#include "api/definitions/IInfrastructureService.h"
#include "api/definitions/IInfrastructureServiceAgent.h"
#include "api/definitions/IInfrastructureServiceAgentFactory.h"
#include "InfrastructureServiceMessage.h"
#include "InfrastructureServiceAgent.h"
#include "InfrastructureServiceAgentFactory.h"
