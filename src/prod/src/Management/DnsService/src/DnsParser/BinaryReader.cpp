// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Types.h"
#include <ktl.h>
#include "BinaryReader.h"

import std;

using namespace DNS;

BinaryReader::BinaryReader(
    __in KBuffer& buffer,
    __in ULONG size
) : _buffer(buffer),
_size(size),
_readPosition(0)
{
}

BinaryReader::BinaryReader(
    __in KBuffer& buffer,
    __in ULONG size,
    __in ULONG position
) : _buffer(buffer),
_size(size),
_readPosition(position)
{
}

BinaryReader::~BinaryReader()
{
}

bool BinaryReader::CanRead(ULONG length) const
{
    auto limit = (std::min)(Size(), _buffer.QuerySize());
    return _readPosition <= limit && length <= limit - _readPosition;
}

template<class T>
bool BinaryReader::Peek(__out T& value) const
{
    if (!CanRead(sizeof(T))) return false;
    std::memcpy(&value, GetReadBuffer(), sizeof(T));
    if constexpr (std::endian::native == std::endian::little)
        value = std::byteswap(value);
    return true;
}

bool BinaryReader::PeekByte(
    __out char& value
) const
{
    return Peek(/*out*/value);
}

bool BinaryReader::ReadByte(
    __out char& value
)
{
    return Read(/*out*/value);
}

bool BinaryReader::ReadUInt16(
    __out USHORT& value
)
{
    return Read(value);
}

bool BinaryReader::ReadUInt32(
    __out ULONG& value
)
{
    return Read(value);
}

bool BinaryReader::ReadBytes(
    __out KBuffer& outBuffer,
    __in ULONG readLength
)
{
    if (readLength > outBuffer.QuerySize() || !CanRead(readLength))
    {
        return false;
    }

    if (readLength) std::memmove(outBuffer.GetBuffer(), GetReadBuffer(), readLength);
    IncrementReadPositionBy(readLength);

    return true;
}

bool BinaryReader::Skip(
    __in ULONG length
)
{
    if (!CanRead(length))
    {
        return false;
    }

    IncrementReadPositionBy(length);

    return true;
}

void BinaryReader::SetReadPosition(
    __in ULONG value
)
{
    _readPosition = value;
    KInvariant(_readPosition <= Size());
}

void BinaryReader::IncrementReadPositionBy(
    __in ULONG value
)
{
    _readPosition += value;
    KInvariant(_readPosition <= Size());
}
