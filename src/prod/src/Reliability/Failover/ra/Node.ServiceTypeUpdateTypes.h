#pragma once

#include "Common/Atomics.h"
#include "Common/ConfigEntry.h"
#include "Common/DateTime.h"
#include "Common/Stopwatch.h"
#include "ServiceModel/reliability/failover/FailoverUnitIdTypes.h"
#include "ServiceModel/reliability/failover/PartitionId.h"
#include "ServiceModel/reliability/failover/ServiceTypeUpdateKind.h"
#include "ServiceModel/ServiceTypeIdentifier.h"

using TimeSpanConfigEntry = Common::ConfigEntry<Common::TimeSpan>;

#include "Infrastructure.IClock.h"
#include "Infrastructure.ExpiringMap.h"
#include "Node.ServiceTypeUpdatePendingLists.h"
#include "Node.ServiceTypeUpdateStalenessChecker.h"
