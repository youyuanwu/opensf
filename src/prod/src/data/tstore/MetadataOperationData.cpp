// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "VersionTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::TStore;

ktl::StatusCode MetadataOperationData::Create(
   /* [in] */ std::uint32_t version,
   /* [in] */ StoreModificationType::Enum modificationType,
   /* [in] */ std::int64_t transactionId,
   /* [in][optional] */ OperationData::SPtr operationData,
   /* [in] */ KAllocator& allocator,
   /* [out] */ MetadataOperationData::CSPtr & result)
{
   ktl::StatusCode status;
   CSPtr output = _new(MetadataOperationData_TAG, allocator) MetadataOperationData(version, modificationType, transactionId, operationData);

   if (!output)
   {
      status = STATUS_INSUFFICIENT_RESOURCES;
      return status;
   }

   status = output->Status();
   if (!ktl::status::succeeded(status))
   {
      return status;
   }

   result = std::move(output);
   return STATUS_SUCCESS;
}

void MetadataOperationData::Serialize()
{
   BinaryWriter writer(GetThisAllocator());
   writer.Write(version_);
   writer.Write(transactionId_);
   writer.Write(static_cast<unsigned char>(modificationType_));
   
   // Write out whether we have valid key bytes.
   bool hasKeyBytes = false;

   if (keyBytesSPtr_ != nullptr)
   {
      hasKeyBytes = true;
   }

   writer.Write(hasKeyBytes);

   Append(*writer.GetBuffer(0));

   if (keyBytesSPtr_ != nullptr)
   {
      Append(*keyBytesSPtr_);
   }
}

MetadataOperationData::CSPtr MetadataOperationData::Deserialize(
   /* [in] */ std::uint32_t version,
   /* [in] */ KAllocator & allocator,
   /* [in][optional] */ OperationData::CSPtr operationData)
{
   KInvariant(operationData != nullptr);
   KInvariant(operationData->BufferCount > 0);

   auto metadataSPtr = (*operationData)[0];
   KInvariant(metadataSPtr != nullptr);

   Utilities::BinaryReader reader(*metadataSPtr, allocator);

   // Read version, version starts from 1.
   std::uint32_t versionRead = 0;
   reader.Read(versionRead);

   // Check version.
   if (versionRead != version)
   {
      // todo throw unsupported exception
      throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
   }

   // Read transaction id.
   std::int64_t transactionId = -1;
   reader.Read(transactionId);

   // Read modification.
   unsigned char modification = 0;
   reader.Read(modification);
   StoreModificationType::Enum modificationType(static_cast<StoreModificationType::Enum>(modification));

   // Read how many value and new value segments there are
   bool hasKeySegment = true;
   reader.Read(hasKeySegment);

   std::uint32_t expectedKeySegmentCount = 1;

   if (hasKeySegment)
   {
      expectedKeySegmentCount = 2;
   }

   if (operationData->BufferCount != expectedKeySegmentCount)
   {
      // todo invalid data exception
      throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
   }

   KBuffer::CSPtr readKeyBytesSPtr;
   OperationData::SPtr keyData = nullptr;

   // Read key
   if (hasKeySegment)
   {
      readKeyBytesSPtr = (*operationData)[1];

      keyData = OperationData::Create(allocator);
      keyData->Append(*readKeyBytesSPtr);
   }

   MetadataOperationData::CSPtr metadataOperationData = nullptr;
   ktl::StatusCode status = MetadataOperationData::Create(version, modificationType, transactionId, keyData, allocator, metadataOperationData);
   Diagnostics::Validate(status);

   return metadataOperationData;
}

//
// Operation data can be null - revisit convention.
//
MetadataOperationData::MetadataOperationData(
   /* [in] */ std::uint32_t version,
   /* [in] */ StoreModificationType::Enum modificationType,
   /* [in] */ std::int64_t transactionId,
   /* [in][optional] */ OperationData::SPtr operationData):
   version_(version),
   modificationType_(modificationType),
   transactionId_(transactionId),
   keyBytesSPtr_(operationData)
{
   Serialize();
}

MetadataOperationData::~MetadataOperationData()
{
}
