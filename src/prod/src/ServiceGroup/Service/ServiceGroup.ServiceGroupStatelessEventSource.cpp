// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceGroup.ServiceGroupStatelessEventSource.h"

import std;
import opensf.common.tracing;

using namespace ServiceGroup;

ServiceGroupStatelessEventSource const & ServiceGroupStatelessEventSource::GetEvents()
{
    static ServiceGroupStatelessEventSource events;
    return events;
}
