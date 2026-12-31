// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceEventWriter.h"
#include <cstdint>

import opensf.failover.events;
import opensf.failover.fm.lookup;

using namespace std;
using namespace Common;
using namespace Reliability;

void ServiceTableUpdateMessageBody::WriteToEtw(std::uint16_t contextSequenceId) const
{
    ReliabilityEventSource::Events->ServiceTableUpdateMessageBody(
        contextSequenceId,
        generation_,
        serviceTableEntries_.size(),
        versionRangeCollection_,
        endVersion_,
        isFromFMM_);
}
