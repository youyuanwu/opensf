// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
   namespace TStore
   {
      class ByteAlignedReaderWriterHelper
      {
      public:
         ByteAlignedReaderWriterHelper();
         ~ByteAlignedReaderWriterHelper();

         static bool IsAligned(std::uint32_t position);
         static void AssertIfNotAligned(std::uint32_t position);
         static void ThrowIfNotAligned(std::uint32_t position);
         static void WritePaddingUntilAligned(BinaryWriter& writer);
         static void ReadPaddingUntilAligned(BinaryReader& reader);
         static void AppendBadFood(BinaryWriter& writer, std::uint32_t size);

      private:
         static void WriteBadFood(BinaryWriter& writer, std::uint32_t size);
         static void ReadBadFood(BinaryReader& reader, std::uint32_t size);
         static std::uint32_t GetNumberOfPaddingBytes(std::uint32_t position);
      };
   }
}
