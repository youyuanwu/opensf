// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Types.h"
#include <ktl.h>
#include "BinaryWriter.h"

import std;

using namespace DNS;

BinaryWriter::BinaryWriter(
    __in KBuffer& buffer
) : _buffer(buffer),
_writePosition(0)
{
}

BinaryWriter::~BinaryWriter()
{
}

template<class T>
bool BinaryWriter::Write(__in T value)
{
    if constexpr (std::endian::native == std::endian::little)
        value = std::byteswap(value);
    return WriteBytes(&value, sizeof(T), sizeof(T));
}

bool BinaryWriter::WriteByte(
    __in char value
)
{
    return Write(value);
}

bool BinaryWriter::WriteUInt16(
    __in USHORT value
)
{
    return Write(value);
}

bool BinaryWriter::WriteUInt32(
    __in ULONG value
)
{
    return Write(value);
}

bool BinaryWriter::WriteBytes(
    __in_bcount(bufferSize) PVOID pBuffer,
    __in ULONG bufferSize,
    __in ULONG writeLength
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
    __in ULONG value
)
{
    _writePosition += value;
    KInvariant(_writePosition <= Size());
}
