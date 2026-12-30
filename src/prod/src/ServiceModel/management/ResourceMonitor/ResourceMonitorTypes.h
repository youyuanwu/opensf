#pragma once

#include "Common/Serializable.h"
#include "Common/FabricSerialization.h"
#include "Common/Global.h"
import opensf.common.json;
#include "Common/TraceEvent.h"
#include "Common/TraceEventContext.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/EntryPointType.h"
#include "ServiceModel/hosting2/CodePackageInstanceIdentifier.h"
#include "ServiceModel/reliability/failover/ConsistencyUnitId.h"
#include "ServiceModel/reliability/failover/FailoverUnitId.h"
#include "ServiceModel/reliability/failover/PartitionId.h"

#include "ResourceMonitorServiceRegistration.h"
#include "ResourceMonitorServiceRegistrationResponse.h"
#include "ResourceUsage.h"
#include "ResourceUsageReport.h"
#include "ApplicationHostEvent.h"
#include "HostUpdateRM.h"
#include "ResourceMeasurement.h"
#include "ResourceMeasurementRequest.h"
#include "ResourceMeasurementResponse.h"
