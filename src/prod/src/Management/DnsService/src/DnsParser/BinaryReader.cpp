// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "BinaryReader.h"

import std;

using namespace DNS;

BinaryReader::BinaryReader(
    KBuffer& buffer,
    std::uint32_t size
) : _buffer(buffer),
_size(size),
_readPosition(0)
{
}

BinaryReader::BinaryReader(
    KBuffer& buffer,
    std::uint32_t size,
    std::uint32_t position
) : _buffer(buffer),
_size(size),
_readPosition(position)
{
}

BinaryReader::~BinaryReader()
{
}

bool BinaryReader::CanRead(std::uint32_t length) const
{
    auto limit = (std::min)(Size(), _buffer.QuerySize());
    return _readPosition <= limit && length <= limit - _readPosition;
}

template<class T>
bool BinaryReader::Peek(T& value) const
{
    if (!CanRead(sizeof(T))) return false;
    std::memcpy(&value, GetReadBuffer(), sizeof(T));
    if constexpr (std::endian::native == std::endian::little)
        value = std::byteswap(value);
    return true;
}

bool BinaryReader::PeekByte(
    char& value
) const
{
    return Peek(/*out*/value);
}

bool BinaryReader::ReadByte(
    char& value
)
{
    return Read(/*out*/value);
}

bool BinaryReader::ReadUInt16(
    std::uint16_t& value
)
{
    return Read(value);
}

bool BinaryReader::ReadUInt32(
    std::uint32_t& value
)
{
    return Read(value);
}

bool BinaryReader::ReadBytes(
    KBuffer& outBuffer,
    std::uint32_t readLength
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
    std::uint32_t length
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
    std::uint32_t value
)
{
    _readPosition = value;
    KInvariant(_readPosition <= Size());
}

void BinaryReader::IncrementReadPositionBy(
    std::uint32_t value
)
{
    _readPosition += value;
    KInvariant(_readPosition <= Size());
}
