// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "StoreTestTypes.h"
#include "Common/Directory.h"
#include "data/utilities/KPath.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace TStoreTests
{
   using namespace ktl;
   using namespace Data::TStore;
   using namespace Data::TestCommon;

   class DiskMetadatTest
   {
   public:
      DiskMetadatTest()
      {
         ktl::StatusCode status = KtlSystem::Initialize(false, &ktlSystem_);
         CODING_ERROR_ASSERT(ktl::status::succeeded(status));
         ktlSystem_->SetStrictAllocationChecks(true);
      }

      ~DiskMetadatTest()
      {
          ktlSystem_->Shutdown();
      }

      KAllocator& GetAllocator()
      {
         return ktlSystem_->NonPagedAllocator();
      }

      StoreTraceComponent::SPtr CreateTraceComponent()
      {
          KGuid guid;
          guid.CreateNew();
          ::FABRIC_REPLICA_ID replicaId = 1;
          int stateProviderId = 1;

          StoreTraceComponent::SPtr traceComponent = nullptr;
          ktl::StatusCode status = StoreTraceComponent::Create(guid, replicaId, stateProviderId, GetAllocator(), traceComponent);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          return traceComponent;
      }

      ktl::io::KFileStream::SPtr GetFileStream()
      {
         CODING_ERROR_ASSERT(fakeStreamSPtr_ != nullptr);
         return fakeStreamSPtr_;
      }

      KString::SPtr CreateFileName(/* [in] */ KString& name)
      {
          KString::SPtr temp = nullptr;
          return CreateFileName(KWString(GetAllocator(), name), temp);
      }

      KString::SPtr CreateFileName(/* [in] */ KWString const & name, /* [out] */ KString::SPtr& currentFilePathSPtr)
      {
         using Data::Utilities::KPath;
         auto directory = Common::Directory::GetCurrentDirectory();
         currentFilePathSPtr = KPath::Combine(directory.c_str(), static_cast<wchar_t const *>(name), GetAllocator());
         return KPath::CreatePath(*currentFilePathSPtr, GetAllocator());
      }

      ktl::Awaitable<void> CreateFileStreamAsync(/* [in] */ KWString& name)
      {
         KWString fileName(GetAllocator(), *CreateFileName(name, currentFilePath_));
         ktl::StatusCode status = co_await FileFormatTestHelper::CreateBlockFile(
             fileName,
             GetAllocator(),
             CancellationToken::None,
             fakeFileSPtr,
             fakeStreamSPtr_);
         expect(ktl::status::succeeded(status)) << fatal;

         status = co_await fakeStreamSPtr_->OpenAsync(*fakeFileSPtr);
         expect(ktl::status::succeeded(status)) << fatal;

         co_return;
      }

      ktl::Awaitable<void> CloseFileStreamAsync(bool removeFile = true)
      {
          if (fakeStreamSPtr_ != nullptr && fakeStreamSPtr_->IsOpen())
          {
              co_await fakeStreamSPtr_->CloseAsync();
              fakeStreamSPtr_ = nullptr;
          }

          if (fakeFileSPtr != nullptr)
          {
              fakeFileSPtr->Close();
              fakeFileSPtr = nullptr;
          }

          if (currentFilePath_ != nullptr && removeFile)
          {
              std::wstring pathToRemove = currentFilePath_->operator wchar_t const *();
              Common::File::Delete(pathToRemove);
              currentFilePath_ = nullptr;
          }
          co_return;
      }

      void Validate(MetadataTable& expectedMetadataTable, MetadataTable& actualMetadataTable)
      {
         CODING_ERROR_ASSERT(expectedMetadataTable.CheckpointLSN == actualMetadataTable.CheckpointLSN);
         Validate(*expectedMetadataTable.Table, *actualMetadataTable.Table);
      }

      ktl::Awaitable<void> FlipBitAndVerifyCorruptionAsync(/* [in] */ std::uint64_t byteIndex, ktl::io::KFileStream& filestream)
      {
          bool hasEx = false;
          // Flip a random bit.
          filestream.Position = byteIndex;
          Common::Random random = Common::Random();

          std::uint8_t bitToFlip = (std::uint8_t)(0x1 << random.Next(8));
          std::uint8_t orginalByte = 0;

          KBuffer::SPtr originalDataSPtr;
          ktl::StatusCode status = KBuffer::Create(1, originalDataSPtr, GetAllocator());
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          std::uint32_t byteLen = 1;
          std::uint32_t byteRead = 0;
          status = co_await filestream.ReadAsync(*originalDataSPtr, byteRead, 0, byteLen);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          CODING_ERROR_ASSERT(byteRead == byteLen);
          BinaryReader br(*originalDataSPtr, GetAllocator());
          br.Read(orginalByte);

          std::uint8_t newByte = orginalByte ^ bitToFlip;

          BinaryWriter bw(GetAllocator());
          bw.Write(newByte);

          filestream.Position = byteIndex;
          co_await filestream.WriteAsync(*bw.GetBuffer(0, 1));

          // Verify we catch the corruption when reading the file.
          MetadataTable::SPtr metadataTableSPtr = nullptr;
          status = MetadataTable::Create(GetAllocator(), metadataTableSPtr);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          filestream.Position = 0;
          try
          {
              co_await MetadataManager::OpenAsync(*metadataTableSPtr, filestream, filestream.Length, GetAllocator(), *CreateTraceComponent());
          }
          catch (...)
          {
              hasEx = true;
              // todo: InvalidDataException 
          }

          CODING_ERROR_ASSERT(hasEx);
          co_await metadataTableSPtr->CloseAsync();
          co_return;
      }

   private:
      KtlSystem* ktlSystem_;
      KBlockFile::SPtr fakeFileSPtr = nullptr;
      ktl::io::KFileStream::SPtr fakeStreamSPtr_ = nullptr;
      KString::SPtr currentFilePath_;

      void Validate(
         /* [in] */ IDictionary<std::uint32_t, FileMetadata::SPtr>& expectedTable,
         /* [in] */ IDictionary<std::uint32_t, FileMetadata::SPtr>& actualTable)
      {
         CODING_ERROR_ASSERT(expectedTable.Count == actualTable.Count);

         KSharedPtr<IEnumerator<KeyValuePair<std::uint32_t, FileMetadata::SPtr>>> enumerator = actualTable.GetEnumerator();

         while (enumerator->MoveNext())
         {
            KeyValuePair<std::uint32_t, FileMetadata::SPtr> entry = enumerator->Current();
            std::uint32_t key = entry.Key;
            FileMetadata::SPtr fileMetadata1SPtr = entry.Value;

            FileMetadata::SPtr fileMetadata2SPtr = nullptr;
            bool result = expectedTable.TryGetValue(key, fileMetadata2SPtr);
            CODING_ERROR_ASSERT(result);

            CODING_ERROR_ASSERT(fileMetadata1SPtr->FileId == fileMetadata2SPtr->FileId);
            CODING_ERROR_ASSERT(fileMetadata1SPtr->FileName->Compare(*fileMetadata2SPtr->FileName) == 0);
            CODING_ERROR_ASSERT(fileMetadata1SPtr->TotalNumberOfEntries == fileMetadata2SPtr->TotalNumberOfEntries);
            CODING_ERROR_ASSERT(fileMetadata1SPtr->NumberOfValidEntries == fileMetadata2SPtr->NumberOfValidEntries);
            CODING_ERROR_ASSERT(fileMetadata1SPtr->CanBeDeleted == fileMetadata2SPtr->CanBeDeleted);
         }
      }

#pragma region test functions
    public:
        ktl::Awaitable<void> WriteRead_MultipleEntries_ShouldSucceed_Test()
       {
          KAllocator& allocator = GetAllocator();
          KWString fileStreamName(allocator, L"WriteRead_MultipleEntries_ShouldSucceed.txt");
          co_await CreateFileStreamAsync(fileStreamName);

          FileMetadata::SPtr fileMetadata1 = nullptr;
          KString::SPtr fileName1SPtr = nullptr;
          ktl::StatusCode status = KString::Create(fileName1SPtr, allocator, L"test1");
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          status = FileMetadata::Create(2, *fileName1SPtr, 2, 2, 2, 2, false, allocator, *CreateTraceComponent(), fileMetadata1);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          FileMetadata::SPtr fileMetadata2 = nullptr;
          KString::SPtr fileName2SPtr = nullptr;
          status = KString::Create(fileName2SPtr, allocator, L"test2");
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          status = FileMetadata::Create(3, *fileName2SPtr, 3, 3, 3, 3, false, allocator, *CreateTraceComponent(), fileMetadata2);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          FileMetadata::SPtr fileMetadata3 = nullptr;
          KString::SPtr fileName3SPtr = nullptr;
          status = KString::Create(fileName3SPtr, allocator, L"test3");
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          status = FileMetadata::Create(4, *fileName3SPtr, 4, 4, 4, 4, false, allocator, *CreateTraceComponent(), fileMetadata3);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          FileMetadata::SPtr fileMetadata4 = nullptr;
          KString::SPtr fileName4SPtr = nullptr;
          status = KString::Create(fileName4SPtr, allocator, L"test4");
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          status = FileMetadata::Create(5, *fileName4SPtr, 5, 5, 5, 5, false, allocator, *CreateTraceComponent(), fileMetadata4);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          MetadataTable::SPtr metadataTable1SPtr = nullptr;
          status = MetadataTable::Create(allocator, metadataTable1SPtr, 10);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata1->FileId, *fileMetadata1);
          MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata2->FileId, *fileMetadata2);
          MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata3->FileId, *fileMetadata3);
          MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata4->FileId, *fileMetadata4);

          ktl::io::KFileStream::SPtr fileStreamSPtr = GetFileStream();
          co_await MetadataManager::WriteAsync(*metadataTable1SPtr, *fileStreamSPtr, allocator);

          // Re-open the metadata.
          MetadataTable::SPtr metadataTable2SPtr = nullptr;
          MetadataTable::Create(allocator, metadataTable2SPtr);

          // Reset position.
          std::uint64_t length = fileStreamSPtr->GetPosition();
          fileStreamSPtr->SetPosition(0);
          co_await MetadataManager::OpenAsync(*metadataTable2SPtr, *fileStreamSPtr, length, allocator, *CreateTraceComponent());

          Validate(*metadataTable1SPtr, *metadataTable2SPtr);
          co_await metadataTable1SPtr->CloseAsync();
          co_await metadataTable2SPtr->CloseAsync();

          co_await CloseFileStreamAsync();
           co_return;
       }

        ktl::Awaitable<void> WriteRead_ToMemoryBuffer_MultipleEntries_ShouldSucceed_Test()
       {
          KAllocator& allocator = GetAllocator();

          FileMetadata::SPtr fileMetadata1 = nullptr;
          KString::SPtr fileName1SPtr = nullptr;
          ktl::StatusCode status = KString::Create(fileName1SPtr, allocator, L"test1");
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          status = FileMetadata::Create(2, *fileName1SPtr, 2, 2, 2, 2, false, allocator, *CreateTraceComponent(), fileMetadata1);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          FileMetadata::SPtr fileMetadata2 = nullptr;
          KString::SPtr fileName2SPtr = nullptr;
          status = KString::Create(fileName2SPtr, allocator, L"test2");
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          status = FileMetadata::Create(3, *fileName2SPtr, 3, 3, 3, 3, false, allocator, *CreateTraceComponent(), fileMetadata2);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          FileMetadata::SPtr fileMetadata3 = nullptr;
          KString::SPtr fileName3SPtr = nullptr;
          status = KString::Create(fileName3SPtr, allocator, L"test3");
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          status = FileMetadata::Create(4, *fileName3SPtr, 4, 4, 4, 4, false, allocator, *CreateTraceComponent(), fileMetadata3);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          FileMetadata::SPtr fileMetadata4 = nullptr;
          KString::SPtr fileName4SPtr = nullptr;
          status = KString::Create(fileName4SPtr, allocator, L"test4");
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          status = FileMetadata::Create(5, *fileName4SPtr, 5, 5, 5, 5, false, allocator, *CreateTraceComponent(), fileMetadata4);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          MetadataTable::SPtr metadataTable1SPtr = nullptr;
          status = MetadataTable::Create(allocator, metadataTable1SPtr, 10);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata1->FileId, *fileMetadata1);
          MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata2->FileId, *fileMetadata2);
          MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata3->FileId, *fileMetadata3);
          MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata4->FileId, *fileMetadata4);

          MemoryBuffer::SPtr writeMemoryStream;
          MemoryBuffer::Create(GetAllocator(), writeMemoryStream);
          co_await MetadataManager::WriteAsync(*metadataTable1SPtr, *writeMemoryStream, allocator);

          // Expandable memory stream currently doesn't support Read. Dump the contents into another memory stream and then validate
          MemoryBuffer::SPtr readMemoryStream;
          MemoryBuffer::Create(*writeMemoryStream->GetBuffer(), GetAllocator(), readMemoryStream);

          // Re-open the metadata.
          MetadataTable::SPtr metadataTable2SPtr = nullptr;
          MetadataTable::Create(allocator, metadataTable2SPtr);

          // Reset position.
          std::uint64_t length = writeMemoryStream->GetPosition();
          co_await MetadataManager::OpenAsync(*metadataTable2SPtr, *readMemoryStream, length, allocator, *CreateTraceComponent());

          Validate(*metadataTable1SPtr, *metadataTable2SPtr);
          co_await metadataTable1SPtr->CloseAsync();
          co_await metadataTable2SPtr->CloseAsync();
           co_return;
       }

        ktl::Awaitable<void> WriteRead_OneEntry_ShouldSucceed_Test()
       {
          KAllocator& allocator = GetAllocator();
          KWString fileStreamName(allocator, L"WriteRead_OneEntry_ShouldSucceed.txt");
          co_await CreateFileStreamAsync(fileStreamName);

          FileMetadata::SPtr fileMetadata1 = nullptr;
          KString::SPtr fileNameSPtr = nullptr;
          ktl::StatusCode status = KString::Create(fileNameSPtr, allocator, L"test");
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));
          status = FileMetadata::Create(2, *fileNameSPtr, 2, 2, 2, 2, false, allocator, *CreateTraceComponent(), fileMetadata1);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          MetadataTable::SPtr metadataTable1SPtr = nullptr;
          status = MetadataTable::Create(allocator, metadataTable1SPtr);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata1->FileId, *fileMetadata1);

          ktl::io::KFileStream::SPtr fileStreamSPtr = GetFileStream();
          co_await MetadataManager::WriteAsync(*metadataTable1SPtr, *fileStreamSPtr, allocator);

          // Re-open the metadata.
          MetadataTable::SPtr metadataTable2SPtr = nullptr;
          MetadataTable::Create(allocator, metadataTable2SPtr);

          // Reset position.
          std::uint64_t length = fileStreamSPtr->GetPosition();
          fileStreamSPtr->SetPosition(0);
          co_await MetadataManager::OpenAsync(*metadataTable2SPtr, *fileStreamSPtr, length, allocator, *CreateTraceComponent());

          Validate(*metadataTable1SPtr, *metadataTable2SPtr);

          co_await metadataTable1SPtr->CloseAsync();
          co_await metadataTable2SPtr->CloseAsync();
          co_await CloseFileStreamAsync();
           co_return;
       }

        ktl::Awaitable<void> WriteRead_EmptyMetadataTable_ShouldSucceed_Test()
       {
          KAllocator& allocator = GetAllocator();
          KWString fileStreamName(allocator, L"WriteRead_EmptyMetadataTable_ShouldSucceed.txt");
          co_await CreateFileStreamAsync(fileStreamName);
          MetadataTable::SPtr metadataTable1SPtr = nullptr;
          ktl::StatusCode status = MetadataTable::Create(allocator, metadataTable1SPtr);
          CODING_ERROR_ASSERT(ktl::status::succeeded(status));

          ktl::io::KFileStream::SPtr fileStreamSPtr = GetFileStream();
          co_await MetadataManager::WriteAsync(*metadataTable1SPtr, *fileStreamSPtr, allocator);

          // Re-open the metadata.
          MetadataTable::SPtr metadataTable2SPtr = nullptr;
          MetadataTable::Create(allocator, metadataTable2SPtr);

          // Reset position.
          std::uint64_t length = fileStreamSPtr->GetPosition();
          fileStreamSPtr->SetPosition(0);
          co_await MetadataManager::OpenAsync(*metadataTable2SPtr, *fileStreamSPtr, length, allocator, *CreateTraceComponent());

          Validate(*metadataTable1SPtr, *metadataTable2SPtr);

          co_await metadataTable1SPtr->CloseAsync();
          co_await metadataTable2SPtr->CloseAsync();
          co_await CloseFileStreamAsync();
           co_return;
       }

        ktl::Awaitable<void> WriteReadByFilename_OneEntry_ShouldSucceed_Test()
       {
           KAllocator& allocator = GetAllocator();
           KString::SPtr filenameSPtr;
           auto status = KString::Create(filenameSPtr, GetAllocator(), L"WriteReadByFilename_OneEntry_ShouldSucceed.txt");
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));

           KString::SPtr filepathSPtr = CreateFileName(*filenameSPtr);

           FileMetadata::SPtr fileMetadata1 = nullptr;
           KString::SPtr fileNameSPtr = nullptr;
           status = KString::Create(fileNameSPtr, allocator, L"test");
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));
           status = FileMetadata::Create(2, *fileNameSPtr, 2, 2, 2, 2, false, allocator, *CreateTraceComponent(), fileMetadata1);
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));

           MetadataTable::SPtr metadataTable1SPtr = nullptr;
           status = MetadataTable::Create(allocator, metadataTable1SPtr);
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));

           MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata1->FileId, *fileMetadata1);

           co_await MetadataManager::WriteAsync(*metadataTable1SPtr, *filepathSPtr, allocator);
           
           // Re-open the metadata.
           MetadataTable::SPtr metadataTable2SPtr = nullptr;
           MetadataTable::Create(allocator, metadataTable2SPtr);

           // Open filestream
           co_await MetadataManager::OpenAsync(*metadataTable2SPtr, *filepathSPtr, allocator, *CreateTraceComponent());

           Validate(*metadataTable1SPtr, *metadataTable2SPtr);

           co_await metadataTable1SPtr->CloseAsync();
           co_await metadataTable2SPtr->CloseAsync();

           Common::File::Delete(filepathSPtr->operator wchar_t const *());
           co_return;
       }

        ktl::Awaitable<void> MetadataFile_WriteAndValid_ShouldSucceed_Test()
       {
           KAllocator& allocator = GetAllocator();
           KString::SPtr filenameSPtr;
           auto status = KString::Create(filenameSPtr, GetAllocator(), L"MetadataFile_WriteAndValid_ShouldSucceed.txt");
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));

           KString::SPtr filepathSPtr = CreateFileName(*filenameSPtr);

           FileMetadata::SPtr fileMetadata1 = nullptr;
           KString::SPtr fileNameSPtr = nullptr;
           status = KString::Create(fileNameSPtr, allocator, L"test");
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));
           status = FileMetadata::Create(2, *fileNameSPtr, 2, 2, 2, 2, false, allocator, *CreateTraceComponent(), fileMetadata1);
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));

           MetadataTable::SPtr metadataTable1SPtr = nullptr;
           status = MetadataTable::Create(allocator, metadataTable1SPtr);
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));

           MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata1->FileId, *fileMetadata1);

           co_await MetadataManager::WriteAsync(*metadataTable1SPtr, *filepathSPtr, allocator);

           co_await MetadataManager::ValidateAsync(*filepathSPtr, allocator);

           co_await metadataTable1SPtr->CloseAsync();

           Common::File::Delete(filepathSPtr->operator wchar_t const *());
           co_return;
       }

        ktl::Awaitable<void> Open_CorruptFile_ThrowsDataCorruptException_Test()
       {
           KAllocator& allocator = GetAllocator();
           KWString fileStreamName(allocator, L"Open_CorruptFile_ThrowsDataCorruptException.txt");
           co_await CreateFileStreamAsync(fileStreamName);

           FileMetadata::SPtr fileMetadata1 = nullptr;
           KString::SPtr fileNameSPtr = nullptr;
           ktl::StatusCode status = KString::Create(fileNameSPtr, allocator, L"test");
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));
           status = FileMetadata::Create(2, *fileNameSPtr, 2, 2, 2, 2, false, allocator, *CreateTraceComponent(), fileMetadata1);
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));

           MetadataTable::SPtr metadataTable1SPtr = nullptr;
           status = MetadataTable::Create(allocator, metadataTable1SPtr);
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));

           MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata1->FileId, *fileMetadata1);

           ktl::io::KFileStream::SPtr fileStreamSPtr = GetFileStream();
           co_await MetadataManager::WriteAsync(*metadataTable1SPtr, *fileStreamSPtr, allocator);

           // Re-open the metadata.
           MetadataTable::SPtr metadataTable2SPtr = nullptr;
           MetadataTable::Create(allocator, metadataTable2SPtr);

           // Reset position.
           std::uint64_t length = fileStreamSPtr->GetPosition();
           fileStreamSPtr->SetPosition(0);
           co_await MetadataManager::OpenAsync(*metadataTable2SPtr, *fileStreamSPtr, length, allocator, *CreateTraceComponent());

           Validate(*metadataTable1SPtr, *metadataTable2SPtr);
           //flipt first bit
           co_await FlipBitAndVerifyCorruptionAsync(0, *fileStreamSPtr);
           //restore the filestream.
           co_await CloseFileStreamAsync(false);
           co_await CreateFileStreamAsync(fileStreamName);

           //flip last bit.
           co_await FlipBitAndVerifyCorruptionAsync(length-1, *GetFileStream());
           //restore the filestream.
           co_await CloseFileStreamAsync(false);
           co_await CreateFileStreamAsync(fileStreamName);

           //flip random bytes
           Common::Random random = Common::Random();
           for (int i = 0; i < 100; i++)
           {
               std::uint64_t byteIndex = static_cast<std::uint64_t>(random.Next(static_cast<int>(length)));
               co_await FlipBitAndVerifyCorruptionAsync(byteIndex, *GetFileStream());
               //restore the filestream.
               co_await CloseFileStreamAsync(false);
               co_await CreateFileStreamAsync(fileStreamName);
           }

           co_await metadataTable1SPtr->CloseAsync();
           co_await metadataTable2SPtr->CloseAsync();
           co_await CloseFileStreamAsync();
           co_return;
       }
    #pragma endregion
   };

   namespace DiskMetadatTestSuite
   {
   struct Cases : DiskMetadatTest
   {
       void WriteRead_MultipleEntries_ShouldSucceed();
       void WriteRead_ToMemoryBuffer_MultipleEntries_ShouldSucceed();
       void WriteRead_OneEntry_ShouldSucceed();
       void WriteRead_EmptyMetadataTable_ShouldSucceed();
       void WriteReadByFilename_OneEntry_ShouldSucceed();
       void MetadataFile_WriteAndValid_ShouldSucceed();
       void Open_CorruptFile_ThrowsDataCorruptException();
   };
       
   void Cases::WriteRead_MultipleEntries_ShouldSucceed()
   {
       SyncAwait(WriteRead_MultipleEntries_ShouldSucceed_Test());
   }

   void Cases::WriteRead_ToMemoryBuffer_MultipleEntries_ShouldSucceed()
   {
       SyncAwait(WriteRead_ToMemoryBuffer_MultipleEntries_ShouldSucceed_Test());
   }

   void Cases::WriteRead_OneEntry_ShouldSucceed()
   {
       SyncAwait(WriteRead_OneEntry_ShouldSucceed_Test());
   }

   void Cases::WriteRead_EmptyMetadataTable_ShouldSucceed()
   {
       SyncAwait(WriteRead_EmptyMetadataTable_ShouldSucceed_Test());
   }

   void Cases::WriteReadByFilename_OneEntry_ShouldSucceed()
   {
       SyncAwait(WriteReadByFilename_OneEntry_ShouldSucceed_Test());
   }

   void Cases::MetadataFile_WriteAndValid_ShouldSucceed()
   {
       SyncAwait(MetadataFile_WriteAndValid_ShouldSucceed_Test());
   }

   //todo:test disable since takes too long and file is very big. move to stress test and verify this test.
   //BOOST_AUTO_TEST_CASE(MetadataFile_ExtremelyLargeMetadata_MultipleFlushesSucceed)
   //{
   //    const ULONG32 NumberOfMetadata = 1024 * 128;
   //    const ULONG64 CheckpointLSN = 17;

   //    KAllocator& allocator = GetAllocator();
   //    KString::SPtr filenameSPtr;
   //    auto status = KString::Create(filenameSPtr, GetAllocator(), L"MetadataFile_ExtremelyLargeMetadata_MultipleFlushesSucceed.txt");
   //    CODING_ERROR_ASSERT(NT_SUCCESS(status));

   //    KString::SPtr filepathSPtr = CreateFileName(*filenameSPtr);

   //    MetadataTable::SPtr metadataTable1SPtr = nullptr;
   //    status = MetadataTable::Create(allocator, metadataTable1SPtr);
   //    CODING_ERROR_ASSERT(NT_SUCCESS(status));

   //    for (ULONG32 i = 1; i < NumberOfMetadata; i++)
   //    {
   //        KString::SPtr fileNameSPtr = nullptr;
   //        status = KString::Create(fileNameSPtr, allocator, L"test");
   //        CODING_ERROR_ASSERT(NT_SUCCESS(status));

   //        FileMetadata::SPtr fileMetadata1 = nullptr;
   //        status = FileMetadata::Create(i, *fileNameSPtr, i, i, i, i, false, allocator, fileMetadata1);
   //        CODING_ERROR_ASSERT(NT_SUCCESS(status));

   //        MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata1->FileId, *fileMetadata1);
   //    }

   //    SyncAwait(MetadataManager::WriteAsync(*metadataTable1SPtr, *filepathSPtr, allocator));

   //    // Re-open the metadata.
   //    MetadataTable::SPtr metadataTable2SPtr = nullptr;
   //    MetadataTable::Create(allocator, metadataTable2SPtr);

   //    // Open filestream
   //    SyncAwait(MetadataManager::OpenAsync(*metadataTable2SPtr, *filepathSPtr, allocator));

   //    Validate(*metadataTable1SPtr, *metadataTable2SPtr);
   //    CloseFileStream();
   //}

   void Cases::Open_CorruptFile_ThrowsDataCorruptException()
   {
       SyncAwait(Open_CorruptFile_ThrowsDataCorruptException_Test());
   }
   
   //Open_PartialFile_ThrowsInvalidDataException()  not testable till FileStream support resize the stream.
   
   //VerifyFileContents   test is ignored.

   //BOOST_AUTO_TEST_CASE(WriteRead_LargeNumberOfEntries_MultipleFlushes_ShouldSucceed)
   //{
   //   // Increase this number once binary read is fixed to not make a copy of the buffer.
   //   ULONG32 numberOfEntries = 100;
   //   LONG64 checkpointLSN = 17L;

   //   KAllocator& allocator = GetAllocator();
   //   KWString fileStreamName(allocator, L"WriteRead_OneEntry_ShouldSucceed.txt");
   //   CreateFileStream(fileStreamName);

   //   MetadataTable::SPtr metadataTable1SPtr = nullptr;
   //   NTSTATUS status = MetadataTable::Create(allocator, metadataTable1SPtr);
   //   CODING_ERROR_ASSERT(NT_SUCCESS(status));

   //   metadataTable1SPtr->CheckpointLSN = checkpointLSN;

   //   for (ULONG32 i = 0; i < numberOfEntries; i++)
   //   {
   //      FileMetadata::SPtr fileMetadata1 = nullptr;
   //      KString::SPtr fileNameSPtr = nullptr;
   //      status = KString::Create(L"test"+i, allocator, fileNameSPtr);
   //      CODING_ERROR_ASSERT(NT_SUCCESS(status));
   //      NTSTATUS status = FileMetadata::Create(i, *fileNameSPtr, i, i, i, i, false, allocator, fileMetadata1);
   //      CODING_ERROR_ASSERT(NT_SUCCESS(status));

   //      MetadataManager::AddFile(*(metadataTable1SPtr->Table), fileMetadata1->FileId, *fileMetadata1);
   //   }

   //   ktl::io::KFileStream::SPtr fileStreamSPtr = GetFileStream();
   //   SyncAwait(MetadataManager::WriteAsync(*metadataTable1SPtr, *fileStreamSPtr, allocator));

   //   // Re-open the metadata.
   //   MetadataTable::SPtr metadataTable2SPtr = nullptr;
   //   MetadataTable::Create(allocator, metadataTable2SPtr);

   //   // Reset position.
   //   ULONG64 length = fileStreamSPtr->GetPosition();
   //   fileStreamSPtr->SetPosition(0);
   //   SyncAwait(MetadataManager::OpenAsync(*metadataTable2SPtr, *fileStreamSPtr, length, allocator));

   //   Validate(*metadataTable1SPtr, *metadataTable2SPtr);
   //}

   // todo: Pending tests.

   ///// <summary>
   ///// Tests the MetadataManager's ability to detect data corruption due to partial file being written.
   ///// </summary>
   //[TestMethod]
   //public async Task Open_PartialFile_ThrowsInvalidDataException()
   //{
   //   Random random = GetRandom();
   //   MetadataTable metadataTable = CreateRandomMetadataTable(random);
   //   await MetadataManager.WriteAsync(metadataTable, TestPath).ConfigureAwait(false);

   //   // Remove the last bytes from the file, one by one, and verify we catch the corruption.
   //   long metadataFileSize = FabricFile.GetSize(TestPath);
   //   Console.WriteLine("FileSize: {0}", metadataFileSize);
   //   for (long removeByteCount = 1; removeByteCount < 128; removeByteCount++)
   //   {
   //      metadataFileSize--;
   //      await this.shrinkFileAndVerifyCorruptionAsync(
   //         metadataFileSize,
   //         string.Format(
   //            "MetadataManager file should catch data corruption if {0} bytes are removed from the end.",
   //            removeByteCount)).ConfigureAwait(false);
   //   }

   //   // Remove a random number of remaining bytes until the file size is 0.
   //   while (metadataFileSize > 0)
   //   {
   //      long bytesToRemove = random.Next(1, checked((int)metadataFileSize));
   //      metadataFileSize -= bytesToRemove;

   //      await this.shrinkFileAndVerifyCorruptionAsync(
   //         metadataFileSize,
   //         "MetadataManager file should catch data corruption if bytes are removed from the end.").ConfigureAwait(false);
   //   }
   //}

   ///// <summary>
   ///// Tests the MetadataManager's ability to detect data corruption due to random bit flips.
   ///// </summary>
   //[TestMethod]
   //public async Task Open_CorruptFile_ThrowsInvalidDataException()
   //{
   //   Random random = GetRandom();

   //   MetadataTable metadataTable = CreateRandomMetadataTable(random);
   //   await MetadataManager.WriteAsync(metadataTable, TestPath).ConfigureAwait(false);

   //   long metadataFileSize = FabricFile.GetSize(TestPath);
   //   Assert.IsTrue(metadataFileSize > 0, "MetadataManager file should have non-zero size.");

   //   // Flip the first and last bytes in the MetadataManager file.
   //   await this.flipBitAndVerifyCorruptionAsync(
   //      random,
   //      0,
   //      "MetadataManager file should catch data corruption if the first byte is flipped.").ConfigureAwait(false);
   //   await this.flipBitAndVerifyCorruptionAsync(
   //      random,
   //      (int)(metadataFileSize - 1),
   //      "MetadataManager file should catch data corruption if the last byte is flipped.").ConfigureAwait(false);

   //   // Flip random bytes in the stream.
   //   for (int i = 0; i < 100; i++)
   //   {
   //      int byteIndex = random.Next((int)metadataFileSize);
   //      await this.flipBitAndVerifyCorruptionAsync(
   //         random,
   //         byteIndex,
   //         string.Format(
   //            "MetadataManager file should catch data corruption if byte {0} is flipped.",
   //            byteIndex)).ConfigureAwait(false);
   //   }
   //}

   static const boost::ut::suite<"DiskMetadatTestSuite"> tests = []
   {
       using boost::ut::operator""_test;
       "DiskMetadatTestSuite/WriteRead_MultipleEntries_ShouldSucceed"_test = [] { Cases().WriteRead_MultipleEntries_ShouldSucceed(); };
       "DiskMetadatTestSuite/WriteRead_ToMemoryBuffer_MultipleEntries_ShouldSucceed"_test = [] { Cases().WriteRead_ToMemoryBuffer_MultipleEntries_ShouldSucceed(); };
       "DiskMetadatTestSuite/WriteRead_OneEntry_ShouldSucceed"_test = [] { Cases().WriteRead_OneEntry_ShouldSucceed(); };
       "DiskMetadatTestSuite/WriteRead_EmptyMetadataTable_ShouldSucceed"_test = [] { Cases().WriteRead_EmptyMetadataTable_ShouldSucceed(); };
       "DiskMetadatTestSuite/WriteReadByFilename_OneEntry_ShouldSucceed"_test = [] { Cases().WriteReadByFilename_OneEntry_ShouldSucceed(); };
       "DiskMetadatTestSuite/MetadataFile_WriteAndValid_ShouldSucceed"_test = [] { Cases().MetadataFile_WriteAndValid_ShouldSucceed(); };
       "DiskMetadatTestSuite/Open_CorruptFile_ThrowsDataCorruptException"_test = [] { Cases().Open_CorruptFile_ThrowsDataCorruptException(); };
   };
   }
}
