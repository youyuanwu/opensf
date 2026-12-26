#pragma once

#include <boost/iterator/filter_iterator.hpp>
#include "AgentTypes.h"
#include "Health.ReportTypes.h"
#include "Hosting.RegistrationTypes.h"
#include "ServiceModel/reliability/failover/ReconfigurationResult.h"
#include "ServiceModel/reliability/failover/ReconfigurationType.h"
#include "ServiceModel/reliability/failover/ReplicaLifeCycleState.h"
#include "ReplicaMessageTypes.h"
#include "Infrastructure.IClock.h"
#include "Infrastructure.FilteredVector.h"
#include "Infrastructure.MessageUtility.h"
#include "Diagnostics.IEventWriter.h"
#include "Diagnostics.ReconfigurationPerformanceData.h"
#include "Upgrade.FabricCodeVersionProperties.h"
#include "FailoverUnitTraceEnumerations.h"
#include "FailoverUnitStates.h"
#include "FailoverUnitReconfigurationStage.h"
#include "ReplicaCloseModeName.h"
#include "ReplicaCloseMode.h"
#include "RetryableErrorStateName.h"
#include "RetryableErrorStateThresholdCollection.h"
#include "RetryableErrorAction.h"
#include "RetryableErrorState.h"
#include "FMMessageStage.h"
#include "FMMessageState.h"
#include "ReplicaUploadState.h"
#include "ReconfigurationState.h"
#include "EndpointPublishState.h"
#include "ServiceTypeRegistrationWrapper.h"
#include "ReplicaStore.h"
#include "ReconfigurationStuckHealthReportDescriptorFactory.h"
#include "Communication.FMMessageData.h"
#include "Communication.RequestFMMessageRetryAction.h"
#include "FailoverUnitEntityExecutionContext.h"

namespace Reliability::ReconfigurationAgentComponent::Infrastructure
{
    template<class T> class SendMessageToFMAction;
}

#include "FailoverUnitTransportUtility.h"
#include "FailoverUnit.h"
