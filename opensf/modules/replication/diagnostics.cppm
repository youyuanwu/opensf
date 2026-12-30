module;

import opensf.fabrictypes;
#include "Common/DateTime.h"
#include "Common/ErrorCode.h"
#include "Common/Global.h"
#include "Common/Stopwatch.h"
#include "Common/StopwatchTime.h"
#include "Common/TraceEvent.h"
#include "Reliability/Replication/Constants.h"
#include "Reliability/Replication/DecayAverage.h"
#include "Reliability/Replication/standarddeviation.h"
#include "Reliability/Replication/ReplicatorState.h"
#include "Reliability/Replication/ReplicaInformation.h"
#include "Reliability/Replication/SecondaryReplicatorTraceInfo.h"
#include "Reliability/Replication/SecondaryReplicatorTraceHandler.h"

export module opensf.replication.diagnostics;

export namespace Common
{
    using ::Common::DateTime;
    using ::Common::Stopwatch;
}

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::Constants;
    using ::Reliability::ReplicationComponent::DecayAverage;
    using ::Reliability::ReplicationComponent::ReplicaInformation;
    using ::Reliability::ReplicationComponent::ReplicatorState;
    using ::Reliability::ReplicationComponent::SecondaryReplicatorTraceHandler;
    using ::Reliability::ReplicationComponent::SecondaryReplicatorTraceInfo;
    using ::Reliability::ReplicationComponent::StandardDeviation;
}
