// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <stdint.h>

namespace Common
{
    namespace TraceSinkType
    {
        enum Enum : std::uint8_t
        {
            ETW = 0,
            TextFile = 1,
            Console = 2
        };
    }
}
