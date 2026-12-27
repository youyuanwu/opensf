// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSerializer.h"
#include "Common/TraceEventWriter.h"
#include "ServiceModel/reliability/failover/ServiceDescriptionTypes.h"
#include "NamingCommonEventSource.h"

import std;
import opensf.common.tracing;
 
namespace Naming
{
    Common::Global<NamingCommonEventSource> NamingCommonEventSource::EventSource = Common::make_global<NamingCommonEventSource>();
}
