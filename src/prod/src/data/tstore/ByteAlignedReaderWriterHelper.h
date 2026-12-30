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

         static bool IsAligned(/* [in] */ std::uint32_t position);
         static void AssertIfNotAligned(/* [in] */ std::uint32_t position);
         static void ThrowIfNotAligned(/* [in] */ std::uint32_t position);
         static void WritePaddingUntilAligned(/* [in] */ BinaryWriter& writer);
         static void ReadPaddingUntilAligned(/* [in] */ BinaryReader& reader);
         static void AppendBadFood(/* [in] */ BinaryWriter& writer, /* [in] */ std::uint32_t size);

      private:
         static void WriteBadFood(/* [in] */ BinaryWriter& writer, /* [in] */ std::uint32_t size);
         static void ReadBadFood(/* [in] */ BinaryReader& reader, /* [in] */ std::uint32_t size);
         static std::uint32_t GetNumberOfPaddingBytes(/* [in] */ std::uint32_t position);
      };
   }
}
