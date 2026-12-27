// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/macro.h"

import std;
import opensf.failover.ra.proxy;

#include "TestApi.RAP.h"

using namespace std;
using namespace Federation;
using namespace Reliability;
using namespace ReliabilityTestApi;
using namespace ReconfigurationAgentComponent;
using namespace ReconfigurationAgentComponentTestApi;

ReconfigurationAgentProxyTestHelper::ReconfigurationAgentProxyTestHelper(Reliability::ReconfigurationAgentComponent::IReconfigurationAgentProxy & rap) :
    rap_(dynamic_cast<ReconfigurationAgentProxy&>(rap))
{
}

vector<FailoverUnitId> ReconfigurationAgentProxyTestHelper::GetItemsInLFUPM()
{
    return rap_.LocalFailoverUnitProxyMapObj.GetAllIds();
}
