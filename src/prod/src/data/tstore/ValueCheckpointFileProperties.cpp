// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;

#define VALUECHECKPOINTFILEPROPERTIES_TAG 'pfCV'

using namespace Data::TStore;
using namespace Data::Utilities;

ValueCheckpointFileProperties::ValueCheckpointFileProperties()
    :valuesHandleSPtr_(nullptr),
    valueCount_(0),
    fileId_(0)
{
}

ValueCheckpointFileProperties::~ValueCheckpointFileProperties()
{
}

ktl::StatusCode ValueCheckpointFileProperties::Create(
    /* [in] */ KAllocator& allocator,
    /* [out] */ ValueCheckpointFileProperties::SPtr& result)
{
    ktl::StatusCode status;
    SPtr output = _new(VALUECHECKPOINTFILEPROPERTIES_TAG, allocator) ValueCheckpointFileProperties();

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

void ValueCheckpointFileProperties::Write(/* [in] */ BinaryWriter& writer)
{
    //TODO: fix size.
    //KSharedPtr<BinaryWriter> writer = &bw;
    ByteAlignedReaderWriterHelper::AssertIfNotAligned(writer.Position);

    // 'ValuesHandle' - BlockHandle
    writer.Write(static_cast<std::uint32_t>(PropertyId::ValuesHandleProp));
    VarInt::Write(writer, BlockHandle::SerializedSize());
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);
    valuesHandleSPtr_->Write(writer);

    // 'ValueCount' - long
    writer.Write(static_cast<std::uint32_t>(PropertyId::ValueCountProp));
    VarInt::Write(writer, static_cast<std::uint32_t>(sizeof(std::uint64_t)));
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);
    writer.Write(valueCount_);

    // 'FileId' - int
    writer.Write(static_cast<std::uint32_t>(PropertyId::FileIdProp));
    VarInt::Write(writer, static_cast<std::uint32_t>(sizeof(std::uint32_t)));
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);
    writer.Write(fileId_);
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);

    ByteAlignedReaderWriterHelper::AssertIfNotAligned(writer.Position);
}

void ValueCheckpointFileProperties::ReadProperty(
    /* [in] */ BinaryReader& reader,
    /* [in] */ std::uint32_t property,
    /* [in] */ std::uint32_t valueSize)
{
    ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);
    switch (static_cast<PropertyId>(property))
    {
    case PropertyId::ValuesHandleProp:
        valuesHandleSPtr_ = BlockHandle::Read(reader, GetThisAllocator());
        break;

    case PropertyId::ValueCountProp:
        reader.Read(valueCount_);
        break;

    case PropertyId::FileIdProp:
        reader.Read(fileId_);
        ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);
        break;

    default:
        FilePropertySection::ReadProperty(reader, property, valueSize);
        ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);
        break;
    }

    ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);   
}
