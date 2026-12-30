// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CollectionTypes.h"

import std;
import opensf.common.tracing;

#define SHAREDBINARYWRITER_TAG 'trWS'

using namespace Data::TStore;
using namespace Data::Utilities;

SharedBinaryWriter::SharedBinaryWriter()
   :BinaryWriter(GetThisAllocator())
{
}

SharedBinaryWriter::~SharedBinaryWriter()
{
}

ktl::StatusCode SharedBinaryWriter::Create(
   /* [in] */ KAllocator& allocator,
   /* [out] */ SharedBinaryWriter::SPtr& result)
{
   result = _new(SHAREDBINARYWRITER_TAG, allocator) SharedBinaryWriter();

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
