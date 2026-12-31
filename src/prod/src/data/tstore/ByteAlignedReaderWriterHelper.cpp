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

ByteAlignedReaderWriterHelper::ByteAlignedReaderWriterHelper()
{
}

ByteAlignedReaderWriterHelper::~ByteAlignedReaderWriterHelper()
{
}

bool ByteAlignedReaderWriterHelper::IsAligned(/* [in] */ std::uint32_t position)
{
   return ByteAlignedReaderWriterHelper::GetNumberOfPaddingBytes(position) == 0;
}

void ByteAlignedReaderWriterHelper::AssertIfNotAligned(/* [in] */ std::uint32_t position)
{
    KInvariant(ByteAlignedReaderWriterHelper::IsAligned(position));
}

void ByteAlignedReaderWriterHelper::ThrowIfNotAligned(/* [in] */ std::uint32_t position)
{
   if (IsAligned(ByteAlignedReaderWriterHelper::IsAligned(position)))
   {
      throw ktl::Exception(STATUS_INTERNAL_DB_CORRUPTION);
   }
}

void ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(/* [in] */ BinaryWriter& writer)
{
   std::uint32_t numberOfPaddingBytes = GetNumberOfPaddingBytes(writer.Position);
   std::uint32_t quotient = static_cast<std::uint32_t>(numberOfPaddingBytes / Constants::BadFoodLength);
   for (std::uint32_t i = 0; i < quotient; i++)
   {
      WriteBadFood(writer, Constants::BadFoodLength);
   }

   std::uint32_t remainder = numberOfPaddingBytes % Constants::BadFoodLength;
   WriteBadFood(writer, remainder);
}

void ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(/* [in] */ BinaryReader& reader)
{
   std::uint32_t numberOfPaddingBytes = GetNumberOfPaddingBytes(reader.Position);

   std::uint32_t quotient = static_cast<std::uint32_t>(numberOfPaddingBytes / Constants::BadFoodLength);
   for (std::uint32_t i = 0; i < quotient; i++)
   {
      ByteAlignedReaderWriterHelper::ReadBadFood(reader, Constants::BadFoodLength);
   }

   // Read remainder
   std::uint32_t remainder = numberOfPaddingBytes % Constants::BadFoodLength;
   KInvariant(remainder < Constants::BadFoodLength);
   ByteAlignedReaderWriterHelper::ReadBadFood(reader, remainder);
}

void ByteAlignedReaderWriterHelper::AppendBadFood(/* [in] */ BinaryWriter& writer, /* [in] */ std::uint32_t size)
{
   std::uint32_t quotient = size / Constants::BadFoodLength;
   for (std::uint32_t i = 0; i < quotient; i++)
   {
      WriteBadFood(writer, Constants::BadFoodLength);
   }

   std::uint32_t remainder = size%Constants::BadFoodLength;
   WriteBadFood(writer, remainder);
}

std::uint32_t ByteAlignedReaderWriterHelper::GetNumberOfPaddingBytes(/* [in] */ std::uint32_t position)
{
   std::uint32_t remainder = position%Constants::Alignment;
   if (remainder == 0)
   {
      return 0;
   }

   std::uint32_t result = Constants::Alignment - remainder;
   KInvariant(result < Constants::Alignment);
   return result;
}

void ByteAlignedReaderWriterHelper::WriteBadFood(/* [in] */ BinaryWriter& writer, /* [in] */ std::uint32_t size)
{
   KInvariant(size <= Constants::BadFoodLength);
   for (std::uint32_t i = 0; i < size; i++)
   {
      writer.Write(std::to_integer<unsigned char>(Constants::BadFood[i]));
   }
}

void ByteAlignedReaderWriterHelper::ReadBadFood(/* [in] */ BinaryReader& reader, /* [in] */ std::uint32_t size)
{
   KInvariant(size <= Constants::BadFoodLength);
   for (std::uint32_t i = 0; i < size; i++)
   {
      unsigned char padding;
      reader.Read(padding);
      KInvariant(std::byte{padding} == Constants::BadFood[i]);
   }
}

