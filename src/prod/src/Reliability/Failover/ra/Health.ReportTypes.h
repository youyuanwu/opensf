#pragma once

#include "Common/ApiMonitoring.ApiNameDescription.h"
#include "Common/StopwatchTime.h"
#include "Transport/TransportFwd.h"
#include "ReplicaStateTypes.h"
#include "ProxyErrorCode.h"
#include "Infrastructure.StateMachineAction.h"

namespace ServiceModel { class HealthReport; }
namespace Transport
{
    class IpcReceiverContext;
    using IpcReceiverContextUPtr = std::unique_ptr<IpcReceiverContext>;
}

#include "Health.HealthContext.h"
#include "Health.HealthReportDescriptorBase.h"
#include "Health.ReplicaHealthEvent.h"
#include "Health.IHealthSubsystemWrapper.h"
#include "Health.ReportReplicaHealthStateMachineAction.h"
#include "PartitionHealthEventDescriptor.h"
#include "ClearWarningErrorHealthReportDescriptor.h"
#include "TransitionErrorCode.h"
#include "TransitionHealthReportDescriptor.h"
#include "ReconfigurationProgressStages.h"
#include "ReconfigurationStuckHealthReportDescriptor.h"
#include "ReconfigurationHealthState.h"
