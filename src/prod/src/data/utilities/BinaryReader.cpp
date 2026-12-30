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

BinaryReader::BinaryReader(
    /* [in] */ KBuffer const & readBuffer,
    /* [in] */ KAllocator & allocator)
    : KObject()
    , memChannel_(allocator)
    , allocator_(allocator)
{
    memChannel_.SetReadFullRequired(true); // Ensures partial reads fails the call

    // Write the content into the channel and reset the cursor
    ktl::StatusCode status = memChannel_.Write(readBuffer.QuerySize(), readBuffer.GetBuffer());
    THROW_ON_FAILURE(status);

    status = memChannel_.ResetCursor();
    THROW_ON_FAILURE(status);
}

std::uint32_t BinaryReader::ReadStringLength(std::uint32_t bytesPerCharacter)
{
    auto length = VarInt::ReadUInt32(*this);
    if (length > memChannel_.Remaining() / bytesPerCharacter)
        throw ktl::Exception(K_STATUS_COULD_NOT_READ_STREAM);
    return length;
}

void BinaryReader::Read(/* [out] */ std::wstring & value)
{
    ASSERT_IFNOT(value.empty(), "BinaryReader: Read string must be empty. It is {0}", value);
    auto length = ReadStringLength(sizeof(char));
    if (length == 0) return;

    std::string utf8;
    try
    {
        utf8.resize(length);
    }
    catch (std::bad_alloc const &)
    {
        memChannel_.Log(STATUS_INSUFFICIENT_RESOURCES);
        throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES);
    }

    auto status = memChannel_.Read(length, utf8.data());
    THROW_ON_FAILURE(status);
    // Preserve the original null-terminated conversion for embedded NULs.
    if (auto end = utf8.find('\0'); end != std::string::npos) utf8.resize(end);
    Common::StringUtility::Utf8ToUtf16(utf8, value);
}

void BinaryReader::Read(/* [out] */ KBuffer::SPtr & value)
{
    std::int32_t length;
    Read(length);

    ASSERT_IFNOT(length >= NULL_KBUFFER_SERIALIZATION_CODE, "Invalid read length in binary reader");

    if (length == NULL_KBUFFER_SERIALIZATION_CODE)
    {
        value = nullptr;
        return;
    }

    ktl::StatusCode status = KBuffer::Create(length, value, allocator_);
    THROW_ON_FAILURE(status);

    status = memChannel_.Read(length, value->GetBuffer());
    THROW_ON_FAILURE(status);
}
