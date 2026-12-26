#pragma once

#include "AgentTypes.h"
#include "Reliability/Failover/common/FailoverConfigTypes.h"
#include "Infrastructure.IClock.h"
#include "Infrastructure.IThrottle.h"
using IntConfigEntry = Common::ConfigEntry<int>;
#include "Node.NodeDeactivationInfo.h"
#include "Node.NodeDeactivationState.h"
#include "Node.NodeDeactivationStateProcessor.h"
#include "Node.PendingReplicaUploadStateProcessor.h"
#include "Node.FMMessageThrottle.h"
#include "Node.NodeState.h"
#include "Node.NodeDeactivationMessageProcessor.h"
