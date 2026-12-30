#pragma once

#ifdef OPENSF_IMPORT_FABRIC_TYPES
#include "Common/ComContracts.h"
import opensf.fabricfaultanalysisservice.internal;
#else
#include <FabricFaultAnalysisService_.h>
#endif
#include "Management/Common/ServiceAgentTypes.h"
#include "query/HandlerTypes.h"
#include "client/ClientServerTransport/FaultMessageTypes.h"
#include "api/definitions/IFaultAnalysisService.h"
#include "api/definitions/IFaultAnalysisServiceAgent.h"
#include "api/definitions/IFaultAnalysisServiceAgentFactory.h"
#include "Constants.h"
#include "FaultAnalysisServiceAgent.h"
#include "FaultAnalysisServiceAgentFactory.h"
#include "FaultAnalysisServiceMessage.h"
#include "FaultAnalysisServiceConfig.h"
#include "ProcessQueryAsyncOperation.h"
#include "ClientRequestAsyncOperation.h"
#include "FaultAnalysisServiceAgentQueryMessageHandler.h"
