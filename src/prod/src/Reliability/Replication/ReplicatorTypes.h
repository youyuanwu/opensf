#pragma once

#include "ServiceModel/InternalFabricTypes.h"
#include "Common/AsyncOperation.h"
#include "Common/ComponentRoot.h"
#include "Common/Win32Types.h"
#include "ReplicationPointers.h"
#include "Constants.h"
#include "EnumOperators.h"
#include "EndpointTypes.h"
#include "Common/AsyncWaitHandle.h"
#include "Common/JobQueue.h"
#include "Common/TextTraceComponent.h"
#include "ServiceModel/ServiceModelPointers.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "Transport/TransportFwd.h"

import opensf.replication.proxies;

#include "ReplicaInformation.h"
#include "ReplicatorState.h"
#include "Replicator.h"

namespace Reliability::ReplicationComponent { class ReplicationFromHeader; }
