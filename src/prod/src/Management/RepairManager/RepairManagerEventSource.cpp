// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RepairRecordTypes.h"

import std;
import opensf.common.tracing;

namespace Management
{
    namespace RepairManager
    {
        Common::Global<RepairManagerEventSource> RepairManagerEventSource::Trace = Common::make_global<RepairManagerEventSource>();
    }
}
