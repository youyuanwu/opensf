// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "BinaryTypes.h"

import std;
import opensf.common.strings;

using namespace ktl;
using namespace Data::Utilities;

BinaryWriter::BinaryWriter(/* [in] */ KAllocator & allocator)
    : KObject()
    , memChannel_(allocator)
    , allocator_(allocator)
{
    memChannel_.SetReadFullRequired(true); // Ensures partial reads fails the call
}

void BinaryWriter::Write(/* [in] */ KStringView const & value, /* [in][optional] */ Encoding encoding)
{
    ASSERT_IFNOT(value.IsNullTerminated(), "BinaryWriter: Write KStringView value is not null terminated");
    if (encoding == Encoding::UTF8)
    {
        Write(Common::StringUtility::Utf16ToUtf8(static_cast<const opensf::utf16::code_unit*>(value)));
        return;
    }

    VarInt::Write(*this, static_cast<std::uint32_t>(value.Length()));
    auto status = memChannel_.Write(static_cast<std::uint32_t>(value.LengthInBytes()), value);
    THROW_ON_FAILURE(status);
}

KBuffer::SPtr BinaryWriter::GetBuffer(/* [in] */ std::uint32_t startPosition)
{
    return GetBuffer(
        startPosition,
        Position - startPosition);
}

KBuffer::SPtr BinaryWriter::GetBuffer(
    /* [in] */ std::uint32_t startPosition,
    /* [in] */ std::uint32_t numberOfBytesToRead)
{
    ASSERT_IFNOT(
        startPosition < Position, 
        "Start position: {0} is less than current position: {1}", 
        startPosition, Position);
    ASSERT_IFNOT(
        numberOfBytesToRead <= (Position - startPosition), 
        "Invalid number of bytes to read, current position: {0}, start position: {1}, bytes to read: {2}", 
        Position, startPosition, numberOfBytesToRead);

    KBuffer::SPtr outBuffer = nullptr;
    ktl::StatusCode status = STATUS_SUCCESS;

    status = KBuffer::Create(
        numberOfBytesToRead,
        outBuffer,
        allocator_,
        BINARYWRITER_TAG);

    THROW_ON_FAILURE(status);

    std::uint32_t actuallyRead;
    
    std::uint32_t currentPosition = Position;
    Position = startPosition;

    status = memChannel_.Read(
        numberOfBytesToRead,
        outBuffer->GetBuffer(),
        &actuallyRead);

    Position = currentPosition;

    THROW_ON_FAILURE(status);

    ASSERT_IFNOT(actuallyRead == numberOfBytesToRead, "BinaryWriter: Could not copy buffer in GetBuffer. ActuallyRead: {0} and BytesToRead: {1}", actuallyRead, numberOfBytesToRead);

    return outBuffer;
}

void BinaryWriter::Reset()
{
    memChannel_.Reset();
}

void BinaryWriter::Write(/* [in][optional] */ KBuffer const * const value)
{
    if (value == nullptr)
    {
        Write(NULL_KBUFFER_SERIALIZATION_CODE);
        return;
    }

    std::uint32_t length = value->QuerySize();
    Write(length);

    ktl::StatusCode status = memChannel_.Write(length, value->GetBuffer());
    THROW_ON_FAILURE(status);
}
