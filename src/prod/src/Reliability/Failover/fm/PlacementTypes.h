#pragma once

#include "Common/ComponentRoot.h"
#include "Common/ConfigEntry.h"
#include "ServiceModel/ApplicationIdentifier.h"
#include "ServiceModel/reliability/failover/FailoverUnitIdTypes.h"
#include "ServiceModel/federation/NodeId.h"
#include "api/definitions/InterfacePointers.h"
#include "Reliability/Failover/FailoverPointers.h"

namespace ServiceModel
{
    class ApplicationLoadInformationQueryResult;
    class ClusterLoadInformationQueryResult;
    class NodeLoadInformationQueryResult;
    class UnplacedReplicaInformationQueryResult;
}

#include "Reliability/LoadBalancing/IPlacementAndLoadBalancing.h"
#include "InstrumentedPLB.h"
