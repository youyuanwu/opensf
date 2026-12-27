#pragma once

#include "Common/Stopwatch.h"
#include "Reliability/Failover/common/UpgradeTypes.h"
#include "Reliability/Failover/common/NodeDescription.h"
#include "ServiceModel/reliability/failover/PartitionId.h"
#include "Reliability/Failover/common/ReplicaFlags.h"
#include "Reliability/Failover/common/PersistenceState.h"
#include "Reliability/Failover/common/ReplicaMessageBody.h"
#include "Reliability/Failover/common/DeleteReplicaMessageBody.h"
#include "NodeDeactivationTypes.h"
#include "StoreData.h"

namespace Reliability::LoadBalancingComponent { class NodeDescription; }

#include "NodeInfo.h"
#include "StateMachineAction.h"
#include "StateMachineTask.h"
#include "Replica.h"
#include "FailoverUnitConfiguration.h"
