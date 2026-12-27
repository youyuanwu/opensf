#pragma once

#include "HealthRecordTypes.h"
#include "Common/JobQueue.h"
#include "Common/TimedAsyncOperation.h"
#include "Common/WaitHandle.h"
#include "Reliability/Failover/fm/FederationTypes.h"
#include "Store/KeyValueReplicaTypes.h"
#include "query/HandlerTypes.h"
#include "systemservices/SystemServiceFilterHeader.h"
#include "systemservices/SystemServiceLocation.h"
#include "systemservices/SystemServiceMessageFilter.h"
#include "IHealthAggregator.h"
#include "HealthManagerReplica.h"
