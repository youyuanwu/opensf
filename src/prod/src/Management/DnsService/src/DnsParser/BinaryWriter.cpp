// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "BinaryWriter.h"

import std;

using namespace DNS;

BinaryWriter::BinaryWriter(
    KBuffer& buffer
) : _buffer(buffer),
_writePosition(0)
{
}

BinaryWriter::~BinaryWriter()
{
}

template<class T>
bool BinaryWriter::Write(T value)
{
    if constexpr (std::endian::native == std::endian::little)
        value = std::byteswap(value);
    return WriteBytes(&value, sizeof(T), sizeof(T));
}

bool BinaryWriter::WriteByte(
    char value
)
{
    return Write(value);
}

bool BinaryWriter::WriteUInt16(
    std::uint16_t value
)
{
    return Write(value);
}

bool BinaryWriter::WriteUInt32(
    std::uint32_t value
)
{
    return Write(value);
}

bool BinaryWriter::WriteBytes(
    /* bufferSize bytes */ void* pBuffer,
    std::uint32_t bufferSize,
    std::uint32_t writeLength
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
    std::uint32_t value
)
{
    _writePosition += value;
    KInvariant(_writePosition <= Size());
}
