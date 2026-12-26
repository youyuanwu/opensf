#pragma once

#include "RuntimeTypes.h"
#include "EndpointTypes.h"
#include "Common/AsyncWaitHandle.h"
#include "Common/JobQueue.h"
#include "Common/TextTraceComponent.h"
#include "ServiceModel/ServiceModelPointers.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "Transport/TransportFwd.h"
#include "ComProxyAsyncEnumOperation.h"
#include "ComProxyStatefulServicePartition.h"
#include "ComProxyStateProvider.h"
#include "ReplicaInformation.h"
#include "ReplicatorState.h"
#include "Replicator.h"

namespace Reliability::ReplicationComponent { class ReplicationFromHeader; }
