// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceCounter.h"
#include "Common/Stopwatch.h"
#include "Common/TraceEventWriter.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "Transport/MessageTypes.h"
#include "Federation/FederationPointers.h"
#include "Federation/Types.h"
#include "Federation/ReceiverContext.h"
#include "Federation/RequestReceiverContext.h"

import std;
import opensf.failover.config;
import opensf.failover.fm.events;
import opensf.failover.fm.manager;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::FailoverManagerComponent;
using namespace std;
using namespace Transport;

TimedRequestReceiverContext::TimedRequestReceiverContext(
    FailoverManager & fm,
    RequestReceiverContextUPtr && context,
    wstring const& action)
    : fm_(fm)
    , context_(move(context))
    , action_(action)
    , stopwatch_()
{
    stopwatch_.Start();
}

void TimedRequestReceiverContext::Reject(ErrorCode const& error, ActivityId const& activityId)
{
    TraceIfSlow();

    context_->Reject(error, activityId);
}

void TimedRequestReceiverContext::Reply(MessageUPtr && reply)
{
    TraceIfSlow();

    context_->Reply(move(reply));
}

void TimedRequestReceiverContext::TraceIfSlow() const
{
    fm_.FailoverUnitCounters->MessageProcessDurationBase.Increment();
    fm_.FailoverUnitCounters->MessageProcessDuration.IncrementBy(static_cast<PerformanceCounterValue>(stopwatch_.ElapsedMilliseconds));

    if (stopwatch_.ElapsedMilliseconds > FailoverConfig::GetConfig().MessageProcessTimeLimit.TotalMilliseconds())
    {
        fm_.MessageEvents.SlowMessageProcess(action_, stopwatch_.ElapsedMilliseconds);
    }
}
