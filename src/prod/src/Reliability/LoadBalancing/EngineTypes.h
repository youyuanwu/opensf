#pragma once

#include "Common/Atomics.h"
#include "Common/ComponentRoot.h"
#include "Common/JobQueue.h"
#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "Common/RootedObject.h"
#include "Common/TextTraceWriter.h"
#include "Common/Timer.h"
#include "ServiceModel/reliability/failover/FailoverUnitIdTypes.h"
#include "api/definitions/InterfacePointers.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "DomainTypes.h"

namespace ServiceModel
{
    class ApplicationLoadInformationQueryResult;
    class ClusterLoadInformationQueryResult;
    class NodeLoadInformationQueryResult;
    class UnplacedReplicaInformationQueryResult;
}

#include "PlacementAndLoadBalancing.h"
