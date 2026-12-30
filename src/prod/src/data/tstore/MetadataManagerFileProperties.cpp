// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;
#define METADATAMANAGERFP_TAG 'pfDM'

using namespace Data::TStore;
using namespace Data::Utilities;

MetadataManagerFileProperties::MetadataManagerFileProperties()
   : fileCount_(0),
   checkpointLSN_(-1),
   metadataHandleSPtr_(nullptr)
{
}

MetadataManagerFileProperties::~MetadataManagerFileProperties()
{
}

bool MetadataManagerFileProperties::Test_IgnoreCheckpointLSN = false;

ktl::StatusCode MetadataManagerFileProperties::Create(
   /* [in] */ KAllocator& allocator,
   /* [out] */ MetadataManagerFileProperties::SPtr& result)
{
   result = _new(METADATAMANAGERFP_TAG, allocator) MetadataManagerFileProperties();

   if (result == nullptr)
   {
      return STATUS_INSUFFICIENT_RESOURCES;
   }

   if (!ktl::status::succeeded(result->Status()))
   {
      // Null Result while fetching failure status with no extra AddRefs or Releases
      return (SPtr(std::move(result)))->Status();
   }

   return STATUS_SUCCESS;
}

void MetadataManagerFileProperties::Write(/* [in] */ BinaryWriter& writer)
{
   KInvariant(metadataHandleSPtr_ != nullptr);
   writer.Write(static_cast<std::uint32_t>(PropertyId::MetadataHandle));
   VarInt::Write(writer, static_cast<std::uint32_t>(BlockHandle::SerializedSize()));
   metadataHandleSPtr_->Write(writer);

   // FileCount
   writer.Write(static_cast<std::uint32_t>(PropertyId::DataFileCount));
   VarInt::Write(writer, static_cast<std::uint32_t>(sizeof(std::uint32_t)));
   writer.Write(static_cast<std::uint32_t>(fileCount_));

   if (Test_IgnoreCheckpointLSN)
   {
       return;
   }

   // 'CheckpointLSN' - LONG64
   writer.Write(static_cast<std::uint32_t>(PropertyId::CheckpointLSN));
   VarInt::Write(writer, static_cast<std::uint32_t>(sizeof(std::int64_t)));
   writer.Write(checkpointLSN_);
}

void MetadataManagerFileProperties::ReadProperty(
   /* [in] */ BinaryReader& reader,
   /* [in] */ std::uint32_t property,
   /* [in] */ std::uint32_t valueSize)
{
   switch (static_cast<PropertyId::Enum>(property))
   {
   case PropertyId::MetadataHandle:
   {
      BlockHandle::SPtr metadataHandleSPtr = BlockHandle::Read(reader, GetThisAllocator());
      MetadataHandleSPtr = *metadataHandleSPtr;
      break;
   }

   case PropertyId::DataFileCount:
   {
      std::uint32_t fileCount = 0;
      reader.Read(fileCount);
      FileCount = fileCount;
      break;
   }

   case PropertyId::CheckpointLSN:
   {
      std::int64_t checkpointLSN = 0;
      reader.Read(checkpointLSN);
      CheckpointLSN = checkpointLSN;
      break;
   }

   default:
      FilePropertySection::ReadProperty(reader, property, valueSize);
      break;
   }
}
