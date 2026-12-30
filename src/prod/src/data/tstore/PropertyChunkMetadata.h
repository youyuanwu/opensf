// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#pragma once

namespace Data
{
   namespace TStore
   {
      class PropertyChunkMetadata
      {
      public:
         PropertyChunkMetadata(/* [in] */ std::uint32_t blockSize);
         ~PropertyChunkMetadata();

         static const std::uint32_t Size = sizeof(std::uint32_t) + 4;

         __declspec(property(get = get_BlockSize)) std::uint32_t BlockSize;
         std::uint32_t get_BlockSize() const
         {
            return blockSize_;
         }

         static PropertyChunkMetadata Read(/* [in] */ BinaryReader& reader);
         void Write(/* [in] */ BinaryWriter& writer);

      private:
         std::uint32_t blockSize_;
      };
   }
}
