#pragma once

#include <sal.h>
#include "ServiceModel/InternalFabricTypes.h"
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"

// Native service declarations take pointers to these interfaces before the
// implementation unit imports their definitions from opensf.api.agents.
struct IFabricChaosReportResult;
struct IFabricNodeTransitionProgressResult;
struct IFabricOrchestrationUpgradeStatusResult;
struct IFabricPartitionDataLossProgressResult;
struct IFabricPartitionQuorumLossProgressResult;
struct IFabricPartitionRestartProgressResult;
struct IFabricStatefulServiceFactory;
struct IFabricStringListResult;
struct IFabricStringResult;
struct IFabricTestCommandStatusResult;
struct IFabricTokenClaimResult;
struct IFabricTokenServiceMetadataResult;
