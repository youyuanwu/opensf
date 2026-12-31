// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "BinaryReader.h"
#include "BinaryWriter.h"

import std;
import opensf.dns.wire;

using namespace DNS;

bool DnsMessageHeader::Deserialize(
    /* [out] */ std::uint16_t& id,
    /* [out] */ std::uint16_t& flags,
    /* [out] */ std::uint16_t& qdCount,
    /* [out] */ std::uint16_t& anCount,
    /* [out] */ std::uint16_t& nsCount,
    /* [out] */ std::uint16_t& adCount,
    /* [in] */ BinaryReader& reader
)
{
    if (!reader.ReadUInt16(/*out*/id))
    {
        return false;
    }

    if (!reader.ReadUInt16(/*out*/flags))
    {
        return false;
    }

    if (!reader.ReadUInt16(/*out*/qdCount))
    {
        return false;
    }

    if (!reader.ReadUInt16(/*out*/anCount))
    {
        return false;
    }

    if (!reader.ReadUInt16(/*out*/nsCount))
    {
        return false;
    }

    if (!reader.ReadUInt16(/*out*/adCount))
    {
        return false;
    }

    return true;
}

bool DnsMessageHeader::Serialize(
    /* [in] */ BinaryWriter& writer,
    /* [in] */ std::uint16_t id,
    /* [in] */ std::uint16_t flags,
    /* [in] */ std::uint16_t qdCount,
    /* [in] */ std::uint16_t anCount,
    /* [in] */ std::uint16_t nsCount,
    /* [in] */ std::uint16_t adCount
)
{
    if (!writer.WriteUInt16(id))
    {
        return false;
    }

    if (!writer.WriteUInt16(flags))
    {
        return false;
    }

    if (!writer.WriteUInt16(qdCount))
    {
        return false;
    }

    if (!writer.WriteUInt16(anCount))
    {
        return false;
    }

    if (!writer.WriteUInt16(nsCount))
    {
        return false;
    }

    if (!writer.WriteUInt16(adCount))
    {
        return false;
    }

    return true;
}
