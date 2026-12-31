// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
namespace Serialization
{
    struct FabricIOBuffer
    {
        FabricIOBuffer()
            : buffer(nullptr)
            , length(0)
        {
        }

        FabricIOBuffer(std::byte * Buffer, std::uint32_t Length)
            : buffer(Buffer)
            , length(Length)
        {
        }


        std::byte * buffer;
        std::uint32_t length;

        void Clear()
        {
            this->buffer = nullptr;
            this->length = 0;
        }
    };
}
