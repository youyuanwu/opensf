// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/IntegerTypes.h"

namespace Common { class TextWriter; }

namespace Hosting2::ApplicationHostCodePackageOperationType
{
    enum Enum : uint32
    {
        Invalid = 0,
        Activate = 1,
        Deactivate = 2,
        Abort = 3,
        ActivateAll = 4,
        DeactivateAll = 5,
        AbortAll = 6,
        FirstValidEnum = Invalid,
        LastValidEnum = AbortAll
    };

    void WriteToTextWriter(Common::TextWriter & w, Enum const & e);
}
