// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import opensf.failover.fm.state;

using namespace Reliability::FailoverManagerComponent;

StateMachineAction::StateMachineAction()
{
}

int StateMachineAction::PerformAction(FailoverManager & failoverManager)
{
    return OnPerformAction(failoverManager);
}
