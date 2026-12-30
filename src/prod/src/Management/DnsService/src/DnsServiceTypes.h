#pragma once

#include "DnsParserTypes.h"
#include "DnsNetworkTypes.h"
#include <sal.h>
#include "StateMachineBase.h"

struct IFabricPropertyManagementClient;
struct IFabricPropertyValueResult;
struct IFabricResolvedServicePartitionResult;
struct IFabricServiceManagementClient;
struct IFabricStatelessServicePartition2;

#include "IFabricResolve.h"
#include "IDnsService.h"
#include "INetworkParams.h"
