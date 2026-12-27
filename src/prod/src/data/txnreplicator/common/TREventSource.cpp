// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "ReplicationTypes.h"

import std;
import opensf.common.tracing;

using namespace Data;
using namespace Common;
using namespace TxnReplicator;

Common::Global<TREventSource> TREventSource::Events = Common::make_global<TREventSource>();
