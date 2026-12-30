// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
   namespace TStore
   {
      class FileMetadata : 
          public KObject<FileMetadata>,
          public KShared<FileMetadata>
      {
         K_FORCE_SHARED(FileMetadata)

      public:

         static ktl::StatusCode
            Create(
               /* [in] */ std::uint32_t fileId,
               /* [in] */ KString& fileName,
               /* [in] */ std::uint64_t totalNumberOfEntries,
               /* [in] */ std::uint64_t numberOfValidEntries,
               /* [in] */ std::uint64_t logicalTimeStamp,
               /* [in] */ std::uint64_t numberOfDeletedEntries,
               /* [in] */ bool canBeDeleted,
               /* [in] */ KAllocator& allocator,
               /* [in] */ StoreTraceComponent & traceComponent,
               /* [out] */ FileMetadata::SPtr& result);

         __declspec(property(get = get_NumberOfValidEntries, put = set_NumberOfValidEntries)) std::int64_t NumberOfValidEntries;
         std::int64_t get_NumberOfValidEntries() const
         {
            return numberOfValidEntries_;
         }

         void set_NumberOfValidEntries(std::int64_t value)
         {
            numberOfValidEntries_ = value;
         }

         __declspec(property(get = get_TotalNumberOfEntries, put = set_TotalNumberOfEntries)) std::int64_t TotalNumberOfEntries;
         std::int64_t get_TotalNumberOfEntries() const
         {
            return totalNumberOfEntries_;
         }

         void set_TotalNumberOfEntries(std::int64_t value)
         {
            totalNumberOfEntries_ = value;
         }

         __declspec(property(get = get_NumberOfDeletedEntries, put = set_NumberOfDeletedEntries)) std::int64_t NumberOfDeletedEntries;
         std::int64_t get_NumberOfDeletedEntries() const
         {
            return numberOfDeletedEntries_;
         }

         void set_NumberOfDeletedEntries(std::int64_t value)
         {
            numberOfDeletedEntries_ = value;
         }

         __declspec(property(get = get_FileId, put = set_FileId)) std::uint32_t FileId;
         std::uint32_t get_FileId() const
         {
            return fileId_;
         }

         void set_FileId(std::uint32_t value)
         {
            fileId_ = value;
         }

         __declspec(property(get = get_ReferenceCount)) std::int64_t ReferenceCount;
         std::int64_t get_ReferenceCount() const
         {
             return referenceCount_;
         }

         __declspec(property(get = get_CanBeDeleted, put = set_CanBeDeleted)) bool CanBeDeleted;
         bool get_CanBeDeleted() const
         {
            return canBeDeleted_;
         }

         void set_CanBeDeleted(bool value)
         {
            canBeDeleted_ = value;
         }

         __declspec(property(get = get_LogicalTimeStamp, put = set_LogicalTimeStamp)) std::int64_t LogicalTimeStamp;
         std::int64_t get_LogicalTimeStamp() const
         {
            return logicalTimeStamp_;
         }

         void set_LogicalTimeStamp(std::int64_t value)
         {
            logicalTimeStamp_ = value;
         }

         __declspec(property(get = get_FileName, put = set_FileName)) KString::SPtr FileName;
         KString::SPtr get_FileName() const
         {
            return fileName_;
         }

         void set_FileName(KString& value)
         {
            fileName_ = &value;
         }

         _declspec(property(get = get_CheckpointFile, put = set_CheckpointFile)) CheckpointFile::SPtr CheckpointFileSPtr;
         CheckpointFile::SPtr get_CheckpointFile() const
         {
             return checkpointFileSPtr_;
         }

         void set_CheckpointFile(/* [in] */ CheckpointFile& value)
         {
             checkpointFileSPtr_ = &value;
         }

         ktl::Awaitable<void> CloseAsync();
         ktl::Awaitable<std::uint64_t> GetFileSizeAsync();
         void Write(/* [in] */ BinaryWriter& writer);

         static FileMetadata::SPtr Read(
             /* [in] */ BinaryReader& reader,
             /* [in] */ KAllocator& allocator,
             /* [in] */ StoreTraceComponent & traceComponent);

         void DecrementValidEntries();

         static std::uint32_t HashFunction(/* [in] */ const FileMetadata::SPtr & key);

         bool TryAddReference();
         void AddReference();
         ktl::Awaitable<void> ReleaseReferenceAsync();

      private:
         std::uint32_t fileId_;
         KString::SPtr fileName_;
         std::uint64_t totalNumberOfEntries_;
         std::atomic<std::int64_t> numberOfValidEntries_;
         std::uint64_t logicalTimeStamp_;
         std::uint64_t numberOfDeletedEntries_;
         bool canBeDeleted_;
         bool isClosed_;
         std::atomic<std::int64_t> referenceCount_;
         Data::TStore::CheckpointFile::SPtr checkpointFileSPtr_;

         StoreTraceComponent::SPtr traceComponent_;

         FileMetadata(
            /* [in] */ std::uint32_t fileId,
            /* [in] */ KString& fileName,
            /* [in] */ std::uint64_t totalNumberOfEntries,
            /* [in] */ std::int64_t numberOfValidEntries,
            /* [in] */ std::uint64_t logicalTimeStamp,
            /* [in] */ std::uint64_t numberOfDeletedEntries,
            /* [in] */ bool canBeDeleted,
            /* [in] */ StoreTraceComponent & traceComponent);
      };
   }
}

