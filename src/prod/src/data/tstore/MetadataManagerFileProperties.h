// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
   namespace TStore
   {
      class MetadataManagerFileProperties : public FilePropertySection
      {
         K_FORCE_SHARED(MetadataManagerFileProperties)
      public:
          //todo: this supposed to be non-static so every instance can decide how it tests it.
         static bool Test_IgnoreCheckpointLSN;

         static ktl::StatusCode
            Create(
               KAllocator& Allocator,
               MetadataManagerFileProperties::SPtr& Result);

         __declspec(property(get = get_FileCount, put = set_FileCount)) std::uint32_t FileCount;
         std::uint32_t get_FileCount() const
         {
            return fileCount_;
         }

         void set_FileCount(std::uint32_t value)
         {
            fileCount_ = value;
         }

         __declspec(property(get = get_MetadataHandleSPtr, put = set_MetadataHandleSPtr)) BlockHandle::SPtr MetadataHandleSPtr;
         BlockHandle::SPtr get_MetadataHandleSPtr() const
         {
            return metadataHandleSPtr_;
         }

         void set_MetadataHandleSPtr(BlockHandle& value)
         {
            metadataHandleSPtr_ = &value;
         }

         __declspec(property(get = get_CheckpointLSN, put = set_CheckpointLSN)) std::int64_t CheckpointLSN;
         std::int64_t get_CheckpointLSN() const
         {
            return checkpointLSN_;
         }

         void set_CheckpointLSN(std::int64_t value)
         {
            checkpointLSN_ = value;
         }

         void Write(BinaryWriter& writer) override;
         void ReadProperty(
            BinaryReader& reader,
            std::uint32_t property,
            std::uint32_t valueSize) override;

      private:
         std::uint32_t fileCount_;
         std::int64_t checkpointLSN_;
         BlockHandle::SPtr metadataHandleSPtr_;

      };
   }
}
