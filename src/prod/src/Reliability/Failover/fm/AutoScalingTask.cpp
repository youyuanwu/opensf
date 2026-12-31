// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.failover.fm.state;

using namespace Reliability::FailoverManagerComponent;


AutoScalingTask::AutoScalingTask(int targetReplicaSetSize) 
    :targetReplicaSetSize_(targetReplicaSetSize)
{
}

void AutoScalingTask::CheckFailoverUnit(LockedFailoverUnitPtr & failoverUnit, std::vector<StateMachineActionUPtr> & actions)
{
    if (failoverUnit->IsToBeDeleted)
    {
        return;
    }

    failoverUnit.EnableUpdate();

    failoverUnit->TargetReplicaSetSize = targetReplicaSetSize_;

    actions.push_back(std::make_unique<TraceAutoScaleAction>(targetReplicaSetSize_));
}
