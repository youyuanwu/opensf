// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;

#define KEYCHECKPOINTFILEPROPERTIES_TAG 'pfCK'

using namespace Data::TStore;
using namespace Data::Utilities;

KeyCheckpointFileProperties::KeyCheckpointFileProperties()
    :keysHandleSPtr_(nullptr),
    keyCount_(0),
    fileId_(0)
{
}

KeyCheckpointFileProperties::~KeyCheckpointFileProperties()
{
}

ktl::StatusCode KeyCheckpointFileProperties::Create(
    /* [in] */ KAllocator& allocator,
    /* [out] */ KeyCheckpointFileProperties::SPtr& result)
{
    ktl::StatusCode status;
    SPtr output = _new(KEYCHECKPOINTFILEPROPERTIES_TAG, allocator) KeyCheckpointFileProperties();

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}

void KeyCheckpointFileProperties::Write(/* [in] */ BinaryWriter& writer)
{
    ByteAlignedReaderWriterHelper::AssertIfNotAligned(writer.Position);

    // 'KeysHandle' - BlockHandle
    writer.Write(static_cast<std::int32_t>(PropertyId::KeysHandleProp));
    VarInt::Write(writer, BlockHandle::SerializedSize());
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);
    keysHandleSPtr_->Write(writer);

    // 'KeyCount' - long
    writer.Write(static_cast<std::int32_t>(PropertyId::KeyCountProp));
    VarInt::Write(writer, static_cast<std::uint32_t>(sizeof(std::uint64_t)));
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);
    writer.Write(keyCount_);

    // 'FileId' - int
    writer.Write(static_cast<std::int32_t>(PropertyId::FileIdProp));
    VarInt::Write(writer, static_cast<std::uint32_t>(sizeof(std::uint32_t)));
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);
    writer.Write(fileId_);
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);

    ByteAlignedReaderWriterHelper::AssertIfNotAligned(writer.Position);
}

void KeyCheckpointFileProperties::ReadProperty(
    /* [in] */ BinaryReader& reader,
    /* [in] */ std::uint32_t property,
    /* [in] */ std::uint32_t valueSize)
{
    ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);
    switch (static_cast<PropertyId>(property))
    {
    case PropertyId::KeysHandleProp:
        keysHandleSPtr_ = BlockHandle::Read(reader, GetThisAllocator());
        break;

    case PropertyId::KeyCountProp:
        reader.Read(keyCount_);
        break;

    case PropertyId::FileIdProp:
        reader.Read(fileId_);
        ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);
        break;

    default:
        FilePropertySection::ReadProperty(reader, property, valueSize);
        break;
    }

    ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);
}
