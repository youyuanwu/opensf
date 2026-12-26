#pragma once

#include <queue>
#include "Common/StopwatchTime.h"
#include "PlacementTypes.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "Reliability/Failover/common/PersistenceState.h"
#include "Reliability/Failover/common/ReplicaFlags.h"
#include "Reliability/Failover/common/ReplicaStates.h"
#include "Reliability/LoadBalancing/ReplicaRole.h"
#include "Reliability/LoadBalancing/LoadMetric.h"
#include "Reliability/LoadBalancing/LoadMetricStats.h"
#include "Reliability/LoadBalancing/LoadOrMoveCostDescription.h"
#include "StoreData.h"
#include "LoadInfo.h"
#include "LoadCache.h"
