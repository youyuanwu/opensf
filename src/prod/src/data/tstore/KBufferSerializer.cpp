// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CollectionTypes.h"

import std;
import opensf.common.tracing;
using namespace Data::TStore;

   KBufferSerializer::KBufferSerializer()
   {
   }

   KBufferSerializer::~KBufferSerializer()
   {
   }

   ktl::StatusCode KBufferSerializer::Create(
      KAllocator & allocator,
      KBufferSerializer::SPtr & result)
   {
      result = _new(BUFFERSERILALIZER_TAG, allocator) KBufferSerializer();

      if (!result)
      {
         return STATUS_INSUFFICIENT_RESOURCES;
      }

      return STATUS_SUCCESS;
   }

   void KBufferSerializer::Write(
      KBuffer::SPtr value,
      BinaryWriter& binaryWriter
   )
   {
      binaryWriter.Write(value.RawPtr());
   }

   KBuffer::SPtr KBufferSerializer::Read(BinaryReader& binaryReader)
   {
      KBuffer::SPtr value;
      binaryReader.Read(value);
      return value;
   }

