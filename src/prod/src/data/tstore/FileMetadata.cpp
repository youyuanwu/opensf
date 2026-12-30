// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"
#include "data/utilities/StorageFile.h"

import std;
import opensf.common.tracing;
#define FILEMETADATA_Tag 'tdMF'

using namespace Data::TStore;
using namespace Data::Utilities;

FileMetadata::FileMetadata(
   /* [in] */ std::uint32_t fileId,
   /* [in] */ KString& fileName,
   /* [in] */ std::uint64_t totalNumberOfEntries,
   /* [in] */ std::int64_t numberOfValidEntries,
   /* [in] */ std::uint64_t logicalTimeStamp,
   /* [in] */ std::uint64_t numberOfDeletedEntries,
   /* [in] */ bool canBeDeleted,
    /* [in] */ StoreTraceComponent & traceComponent)
   : fileId_(fileId),
   fileName_(&fileName),
   totalNumberOfEntries_(totalNumberOfEntries),
   numberOfValidEntries_(numberOfValidEntries),
   logicalTimeStamp_(logicalTimeStamp),
   numberOfDeletedEntries_(numberOfDeletedEntries),
   canBeDeleted_(canBeDeleted),
   isClosed_(false),
   referenceCount_(1), // Start with reference count 1 to account for adding ref on creation time.
   traceComponent_(&traceComponent)
{
}

FileMetadata:: ~FileMetadata()
{
   // todo: Might need to delete checkpoint files, based on flasg.
}

ktl::StatusCode FileMetadata::Create(
   /* [in] */ std::uint32_t fileId,
   /* [in] */ KString& fileName,
   /* [in] */ std::uint64_t totalNumberOfEntries,
   /* [in] */ std::uint64_t numberOfValidEntries,
   /* [in] */ std::uint64_t logicalTimeStamp,
   /* [in] */ std::uint64_t numberOfDeletedEntries,
   /* [in] */ bool canBeDeleted,
   /* [in] */ KAllocator& allocator,
   /* [in] */ StoreTraceComponent & traceComponent,
   /* [out] */ FileMetadata::SPtr& result)
{
   result = _new(FILEMETADATA_Tag, allocator) FileMetadata(
      fileId,
      fileName,
      totalNumberOfEntries,
      numberOfValidEntries,
      logicalTimeStamp,
      numberOfDeletedEntries,
      canBeDeleted,
      traceComponent);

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

ktl::Awaitable<std::uint64_t> FileMetadata::GetFileSizeAsync()
{
    //todo: replace checkpointfile internal getfilesize method with common file utility method.
    STORE_ASSERT(checkpointFileSPtr_ != nullptr, "FileMetadata::checkpointFileSPtr_ is null");
    return checkpointFileSPtr_->GetTotalFileSizeAsync(GetThisAllocator());
}

void FileMetadata::Write(/* [in] */ BinaryWriter& writer)
{
    // Asert is aligned
    writer.Write(totalNumberOfEntries_);
    writer.Write(numberOfValidEntries_.load());
    writer.Write(numberOfDeletedEntries_);
    writer.Write(logicalTimeStamp_);

    // Padding needed for the fields below
    writer.Write(fileId_);
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);

    writer.Write(*fileName_);
    ByteAlignedReaderWriterHelper::WritePaddingUntilAligned(writer);
}

//
// Serialization is 8 byte aligned. 
//
// Padding is needd for fileId, fileName and canBeDleted flags.
FileMetadata::SPtr FileMetadata::Read(
    /* [in] */ BinaryReader& reader,
    /* [in] */ KAllocator& allocator,
    /* [in] */ StoreTraceComponent & traceComponent)
{
    std::uint64_t totalNumberOfEntries = 0;
    reader.Read(totalNumberOfEntries);

    std::uint64_t numberOfValidEntries = 0;
    reader.Read(numberOfValidEntries);

    std::uint64_t numberOfDeletedEntries = 0;
    reader.Read(numberOfDeletedEntries);

    std::uint64_t logicalTimeStamp = 0;
    reader.Read(logicalTimeStamp);

    std::uint32_t fileId = 0;
    reader.Read(fileId);
    ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);

    KString::SPtr fileName = nullptr;
    reader.Read(fileName);
    ASSERT_IFNOT(fileName != nullptr, "{0}: filename should not be null", traceComponent.AssertTag);
    ByteAlignedReaderWriterHelper::ReadPaddingUntilAligned(reader);

    FileMetadata::SPtr fileMetdataSPtr = nullptr;
    ktl::StatusCode status = FileMetadata::Create(
        fileId, 
        *fileName, 
        totalNumberOfEntries, 
        numberOfValidEntries, 
        logicalTimeStamp, 
        numberOfDeletedEntries, 
        false, 
        allocator, 
        traceComponent, 
        fileMetdataSPtr);
    Diagnostics::Validate(status);
    return fileMetdataSPtr;
}

void FileMetadata::DecrementValidEntries()
{
    --numberOfValidEntries_;
}


std::uint32_t FileMetadata::HashFunction(const FileMetadata::SPtr & key)
{
    return key->FileId;
}

bool FileMetadata::TryAddReference()
{
    auto refCount = referenceCount_.load();
    while (refCount != 0)
    {
        if (referenceCount_.compare_exchange_weak(refCount, refCount + 1)) { return true; }
    }
    return false;
}

void FileMetadata::AddReference()
{
    std::int64_t refCount = ++referenceCount_;

    STORE_ASSERT(refCount >= 2, "Unbalanced AddRef-ReleaseRef detected! RefCount: {1}", refCount);
}

ktl::Awaitable<void> FileMetadata::ReleaseReferenceAsync()
{
    std::int64_t refCount = --referenceCount_;
    STORE_ASSERT(refCount >= 0, "Unbalanced AddRef-ReleaseRef detected! {1}", refCount);

    if (refCount == 0)
    {
        co_await CloseAsync();
    }
}

ktl::Awaitable<void> FileMetadata::CloseAsync() 
{
    try
    {
        if (isClosed_)
        {
            co_return;
        }

        if (checkpointFileSPtr_ != nullptr)
        {
            KString::SPtr keyFileNameSPtr = checkpointFileSPtr_->KeyCheckpointFileNameSPtr;
            KString::SPtr valueFileNameSPtr = checkpointFileSPtr_->ValueCheckpointFileNameSPtr;

            co_await checkpointFileSPtr_->CloseAsync();

            if (canBeDeleted_)
            {
                KStringView keyFileName(*keyFileNameSPtr);
                KStringView valueFileName(*valueFileNameSPtr);

                StoreEventSource::Events->FileMetadataDeleteKeyValue(
                    traceComponent_->PartitionId,
                    traceComponent_->TraceTag,
                    ToStringLiteral(keyFileName),
                    ToStringLiteral(valueFileName));

                auto errorCode = StorageFile::Delete(keyFileName.operator wchar_t const *());
                if (errorCode.IsSuccess() == false)
                {
                    throw ktl::Exception(errorCode.ToHResult());
                }

                errorCode = StorageFile::Delete(valueFileName.operator wchar_t const *());
                if (errorCode.IsSuccess() == false)
                {
                    throw ktl::Exception(errorCode.ToHResult());
                }
            }

            isClosed_ = true;
        }
    }
    catch (ktl::Exception const & exception)
    {
        StoreEventSource::Events->FileMetadataCloseException(
            traceComponent_->PartitionId,
            traceComponent_->TraceTag,
            static_cast<std::int64_t>(exception.GetStatus()));
        throw;
    }
}
