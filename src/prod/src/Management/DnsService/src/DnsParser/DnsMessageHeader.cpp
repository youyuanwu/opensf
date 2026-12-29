// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "BinaryReader.h"
#include "BinaryWriter.h"

import opensf.dns.wire;

using namespace DNS;

bool DnsMessageHeader::Deserialize(
    USHORT& id,
    USHORT& flags,
    USHORT& qdCount,
    USHORT& anCount,
    USHORT& nsCount,
    USHORT& adCount,
    BinaryReader& reader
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
    BinaryWriter& writer,
    USHORT id,
    USHORT flags,
    USHORT qdCount,
    USHORT anCount,
    USHORT nsCount,
    USHORT adCount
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
