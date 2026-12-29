// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ErrorCode.h"
#include "Common/TraceEventWriter.h"
#include "TREventSource.h"

import std;
import opensf.common.tracing;

using namespace TxnReplicator;

Common::Global<TREventSource> TREventSource::Events = Common::make_global<TREventSource>();
