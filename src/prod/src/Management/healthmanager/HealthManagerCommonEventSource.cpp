// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "HealthRecordTypes.h"

import std;
import opensf.common.tracing;

namespace Management
{
    namespace HealthManager
    {
        Common::Global<HealthManagerCommonEventSource> HealthManagerCommonEventSource::Trace = Common::make_global<HealthManagerCommonEventSource>();
    }
}
