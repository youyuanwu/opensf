// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#include "Common/FormatHandler.h"

import std;
import opensf.common.tracing;
import opensf.servicemodel.events;
import opensf.servicemodel.failover;

using namespace std;
using namespace Common;
using namespace Reliability;
using namespace ServiceModel;

bool FailoverUnitId::get_IsFM() const
{
    return guid_ == ServiceModel::Constants::FMServiceGuid;
}

void FailoverUnitId::WriteToEtw(std::uint16_t contextSequenceId) const
{
    ServiceModelEventSource::Trace->FailoverUnitId(
        contextSequenceId,
        guid_);
}
