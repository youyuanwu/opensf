// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceTaskCodes.h"

import opensf.common.tracing;
import opensf.transport.events;

namespace Transport
{
    extern TransportEventSource const trace{};
    Common::TextTraceComponent<Common::TraceTaskCodes::Transport> textTrace;
}

