// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceCorrelatedEvent.h"
#include <cstdint>
#include "Common/CommonEventSource.h"
#include "Common/StringLiteral.h"

import std;

using namespace Common;

void TraceCorrelatedEventBase::TraceConstantString(std::uint16_t contextSequenceId, StringLiteral const & optionalText)
{
    CommonEventSource::Events->TraceConstantString(contextSequenceId, optionalText);
}
