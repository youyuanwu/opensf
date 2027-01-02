// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>

namespace ServiceModel
{
    struct ContainerInfoData
    {
        static constexpr bool json_reflected = true;
        std::wstring Content;
    };
}
