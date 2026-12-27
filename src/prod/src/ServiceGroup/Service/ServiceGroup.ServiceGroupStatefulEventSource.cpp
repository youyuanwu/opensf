// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceGroup.ServiceGroupStatefulEventSource.h"

import std;
import opensf.common.tracing;

using namespace ServiceGroup;

ServiceGroupStatefulEventSource const & ServiceGroupStatefulEventSource::GetEvents()
{
    static ServiceGroupStatefulEventSource events;
    return events;
}
