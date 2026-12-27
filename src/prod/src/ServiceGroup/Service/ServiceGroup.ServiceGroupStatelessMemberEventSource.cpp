// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceGroup.ServiceGroupStatelessMemberEventSource.h"

import std;
import opensf.common.tracing;

using namespace ServiceGroup;

ServiceGroupStatelessMemberEventSource const & ServiceGroupStatelessMemberEventSource::GetEvents()
{
    static ServiceGroupStatelessMemberEventSource events;
    return events;
}
