#pragma once

#ifdef OPENSF_IMPORT_FABRIC_TYPES
#include "Common/ComContracts.h"
import opensf.fabrictokenvalidationservice.internal;
#else
#include <FabricTokenValidationService_.h>
#endif
#include "Management/Common/ServiceAgentTypes.h"
#include "ServiceModel/ManagementTypes.h"
#include "api/definitions/ITokenValidationService.h"
#include "api/definitions/ITokenValidationServiceAgent.h"
#include "api/definitions/ITokenValidationServiceAgentFactory.h"
#include "Constants.h"
#include "TokenValidationServiceConfig.h"
#include "GetServiceMetadataReply.h"
#include "TokenValidationServiceAgent.h"
#include "TokenValidationServiceAgentFactory.h"
