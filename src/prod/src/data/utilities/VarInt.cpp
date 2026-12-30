// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "BinaryTypes.h"

import std;

using namespace Data::Utilities;

std::int32_t VarInt::GetSerializedSize(/* [in] */ std::int32_t value)
{
    return GetSerializedSize(static_cast<std::uint32_t>(value));
}

std::int32_t VarInt::GetSerializedSize(/* [in] */ std::uint32_t value)
{
    if (value < MinTwoByteValue_)
    {
        return 1;
    }
    else if (value < MinThreeByteValue_)
    {
        return 2;
    }
    else if (value < MinFourByteValue_)
    {
        return 3;
    }
    else if (value < MinFiveByteValue_)
    {
        return 4;
    }

    return 5;
}

std::int32_t VarInt::ReadInt32(/* [in] */ BinaryReader & reader)
{
    std::uint32_t result = ReadUInt32(reader);
    return static_cast<std::int32_t>(result);
}

std::uint32_t VarInt::ReadUInt32(/* [in] */ BinaryReader & reader)
{
    std::uint32_t value = 0;

    for (std::int32_t c = 0; c < Chunks; c++)
    {
        // Read one byte.
        std::uint8_t b;
        reader.Read(b);

        // The bytes are serialized from the low-order bits to high-order bits in 7-bit chunks.
        std::int32_t temp = (b & ByteMask_) << (7 * c);
        std::uint32_t chunk;

        if (temp < 0) {
            chunk = UINT_MAX + temp + 1;
        }
        else {
            chunk = static_cast<std::uint32_t>(temp);
        }

        // Add in the new 7-bit chunk in the correct final place.
        value |= chunk;

        // Check if there are more 7-bit chunks.
        if ((b & MoreBytesMask_) == 0)
        {
            break;
        }
    }

    return value;
}

void VarInt::Write(/* [in] */ BinaryWriter & writer, /* [in] */ std::int32_t value)
{
    Write(writer, static_cast<std::uint32_t>(value));
}

void VarInt::Write(/* [in] */ BinaryWriter & writer, /* [in] */ std::uint32_t value)
{
    std::uint32_t bytes = value;

    for (std::int32_t c = 0; c < Chunks; c++)
    {
        // Serialize in 7-bit chunks from the low-order bits to the high-order bits.
        std::uint8_t b = static_cast<std::uint8_t>(bytes & ByteMask_);

        // Check if there are more byte chunks to serialize.
        if (bytes < MoreBytesMask_)
        {
            writer.Write(b);
            break;
        }
        else
        {
            // Write the 7-bit chunk with the MSB 1-bit set to indicate more bytes will be written.
            writer.Write(static_cast<std::uint8_t>(MoreBytesMask_ | b));

            // Shift the value down by 7-bits to prepare for writing the next 7-bit chunk.
            bytes >>= 7;
        }
    }
}
