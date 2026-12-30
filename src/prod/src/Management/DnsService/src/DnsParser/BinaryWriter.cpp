// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "BinaryWriter.h"

import std;

using namespace DNS;

BinaryWriter::BinaryWriter(
    /* [in] */ KBuffer& buffer
) : _buffer(buffer),
_writePosition(0)
{
}

BinaryWriter::~BinaryWriter()
{
}

template<class T>
bool BinaryWriter::Write(/* [in] */ T value)
{
    if constexpr (std::endian::native == std::endian::little)
        value = std::byteswap(value);
    return WriteBytes(&value, sizeof(T), sizeof(T));
}

bool BinaryWriter::WriteByte(
    /* [in] */ char value
)
{
    return Write(value);
}

bool BinaryWriter::WriteUInt16(
    /* [in] */ std::uint16_t value
)
{
    return Write(value);
}

bool BinaryWriter::WriteUInt32(
    /* [in] */ std::uint32_t value
)
{
    return Write(value);
}

bool BinaryWriter::WriteBytes(
    /* [in][byte_count(bufferSize)] */ void* pBuffer,
    /* [in] */ std::uint32_t bufferSize,
    /* [in] */ std::uint32_t writeLength
)
{
    if (writeLength > bufferSize || GetWritePosition() > Size() || writeLength > FreeSpace() ||
        (writeLength && !pBuffer))
    {
        return false;
    }

    if (writeLength) std::memmove(GetWriteBuffer(), pBuffer, writeLength);
    IncrementWritePositionBy(writeLength);

    return true;
}

void BinaryWriter::IncrementWritePositionBy(
    /* [in] */ std::uint32_t value
)
{
    _writePosition += value;
    KInvariant(_writePosition <= Size());
}
