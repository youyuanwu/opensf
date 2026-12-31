// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StringLiteral.h"
#include <cstdint>

import std;
import opensf.client.config;

namespace Client
{
    // -------------------------------
    // Tracing
    // -------------------------------
    Common::StringLiteral const Constants::FabricClientSource("FabricClient");

    Common::StringLiteral const Constants::HealthClientReportSource("Report");
    Common::StringLiteral const Constants::HealthClientSequenceStreamSource("SS");

    std::int64_t Constants::CurrentNotificationHandlerId(0L);

}
