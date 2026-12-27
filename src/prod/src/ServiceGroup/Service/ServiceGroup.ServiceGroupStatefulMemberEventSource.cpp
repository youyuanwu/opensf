// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceGroup.ServiceGroupStatefulMemberEventSource.h"

import std;
import opensf.common.tracing;

using namespace ServiceGroup;

ServiceGroupStatefulMemberEventSource const & ServiceGroupStatefulMemberEventSource::GetEvents()
{
    static ServiceGroupStatefulMemberEventSource events;
    return events;
}
