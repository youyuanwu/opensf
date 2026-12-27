// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceGroup.ServiceGroupReplicationEventSource.h"

import std;
import opensf.common.tracing;

using namespace ServiceGroup;

ServiceGroupReplicationEventSource const & ServiceGroupReplicationEventSource::GetEvents()
{
    static ServiceGroupReplicationEventSource events;
    return events;
}
