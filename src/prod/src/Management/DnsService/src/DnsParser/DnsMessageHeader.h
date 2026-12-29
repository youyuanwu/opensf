// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace DNS
{
    class BinaryReader;
    class BinaryWriter;

    namespace DnsMessageHeader
    {
        bool Deserialize(
            std::uint16_t& id,
            std::uint16_t& flags,
            std::uint16_t& qdCount,
            std::uint16_t& anCount,
            std::uint16_t& nsCount,
            std::uint16_t& adCount,
            BinaryReader& reader
        );

        bool Serialize(
            BinaryWriter& writer,
            std::uint16_t id,
            std::uint16_t flags,
            std::uint16_t qdCount,
            std::uint16_t anCount,
            std::uint16_t nsCount,
            std::uint16_t adCount
        );
    };
}
