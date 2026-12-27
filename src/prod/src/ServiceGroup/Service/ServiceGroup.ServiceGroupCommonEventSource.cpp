// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceGroup.ServiceGroupCommonEventSource.h"

import std;
import opensf.common.tracing;

using namespace ServiceGroup;

ServiceGroupCommonEventSource const & ServiceGroupCommonEventSource::GetEvents()
{
    static ServiceGroupCommonEventSource events;
    return events;
}
