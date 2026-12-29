// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Serialization
{
    struct FabricTypeInformation
    {
        std::uint8_t const * buffer;
        std::uint32_t length;
        static std::uint32_t const LengthMax = 100 * 1024 * 1024; // 100 MB

        void Clear()
        {
            this->buffer = nullptr;
            this->length = 0;
        }
    };
}
