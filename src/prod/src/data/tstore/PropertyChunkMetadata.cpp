// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;
using namespace ktl;
using namespace Data::TStore;
using namespace Data::Utilities;

const std::uint32_t PropertyChunkMetadata::Size;

PropertyChunkMetadata::PropertyChunkMetadata(/* [in] */ std::uint32_t blockSize)
   :blockSize_(blockSize)
{
}

PropertyChunkMetadata::~PropertyChunkMetadata()
{
}

PropertyChunkMetadata PropertyChunkMetadata::Read(/* [in] */ BinaryReader& reader)
{
   ByteAlignedReaderWriterHelper::ThrowIfNotAligned(reader.Position);

   std::uint32_t currentBlockSize = 0;
   reader.Read(currentBlockSize);
   ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);

   PropertyChunkMetadata propertyChunkMetadata(currentBlockSize);

   return propertyChunkMetadata;
}

void PropertyChunkMetadata::Write(/* [in] */ BinaryWriter& writer)
{
   ByteAlignedReaderWriterHelper::AssertIfNotAligned(writer.Position);

   writer.Write(blockSize_);
   ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);

   ByteAlignedReaderWriterHelper::AssertIfNotAligned(writer.Position);
}
