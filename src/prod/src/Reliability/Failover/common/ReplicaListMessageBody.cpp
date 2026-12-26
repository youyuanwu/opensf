// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/IntegerTypes.h"

import std;
import opensf.common.formatting;
import opensf.failover.events;
import opensf.failover.reconfiguration;

using namespace std;
using namespace Common;
using namespace Reliability;

void ReplicaListMessageBody::WriteToEtw(uint16 contextSequenceId) const
{
    // TODO: structured tracing for a map
    ReliabilityEventSource::Events->ReplicaListMessageBody(
        contextSequenceId,
		wformatString(*this));                
}
