// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;

#define KEYCHUNKMETADATA_TAG 'dmCK'

using namespace Data::TStore;
using namespace Data::Utilities;

const std::uint32_t KeyChunkMetadata::Size;

KeyChunkMetadata::KeyChunkMetadata(/* [in] */ std::uint32_t blockSize)
    :blockSize_(blockSize)
{
}

KeyChunkMetadata KeyChunkMetadata::Read(/* [in] */ BinaryReader& reader)
{
    ByteAlignedReaderWriterHelper::AssertIfNotAligned(reader.Position);

    std::uint32_t currentBlockSize = 0;
    reader.Read(currentBlockSize);

    ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);
    ByteAlignedReaderWriterHelper::AssertIfNotAligned(reader.Position);

    KeyChunkMetadata keyChunkMetadata(currentBlockSize);
    return keyChunkMetadata;

}

void KeyChunkMetadata::Write(/* [in] */ BinaryWriter& writer)
{
    ByteAlignedReaderWriterHelper::AssertIfNotAligned(writer.Position);
    writer.Write(blockSize_);
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);
    ByteAlignedReaderWriterHelper::AssertIfNotAligned(writer.Position);
}
