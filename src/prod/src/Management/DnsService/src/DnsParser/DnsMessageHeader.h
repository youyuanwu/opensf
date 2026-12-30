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
            /* [out] */ std::uint16_t& id,
            /* [out] */ std::uint16_t& flags,
            /* [out] */ std::uint16_t& qdCount,
            /* [out] */ std::uint16_t& anCount,
            /* [out] */ std::uint16_t& nsCount,
            /* [out] */ std::uint16_t& adCount,
            /* [in] */ BinaryReader& reader
        );

        bool Serialize(
            /* [in] */ BinaryWriter& writer,
            /* [in] */ std::uint16_t id,
            /* [in] */ std::uint16_t flags,
            /* [in] */ std::uint16_t qdCount,
            /* [in] */ std::uint16_t anCount,
            /* [in] */ std::uint16_t nsCount,
            /* [in] */ std::uint16_t adCount
        );
    };
}
