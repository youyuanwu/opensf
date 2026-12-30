// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"
#include "data/utilities/StorageFile.h"

import std;
import opensf.common.tracing;

using namespace Data::TStore;
using namespace Data::Utilities;


ValueCheckpointFile::ValueCheckpointFile(
    /* [in] */ KString& filename,
    /* [in] */ std::uint32_t fileId,
    /* [in] */ KBlockFile & file,
    /* [in] */ StoreTraceComponent & traceComponent) :
    filenameSPtr_(&filename),
    fileSPtr_(&file),
    traceComponent_(&traceComponent)
{
    StreamPool::StreamFactoryType fileStreamFactoryDelegate;
    fileStreamFactoryDelegate.Bind(this, &ValueCheckpointFile::CreateFileStreamAsync);
    ktl::StatusCode status = StreamPool::Create(fileStreamFactoryDelegate, GetThisAllocator(), streamPool_);
    if (!ktl::status::succeeded(status))
    {
        this->SetConstructorStatus(status);
        return;
    }

    status = ValueCheckpointFileProperties::Create(GetThisAllocator(), propertiesSPtr_);
    if (!ktl::status::succeeded(status))
    {
        this->SetConstructorStatus(status);
        return;
    }

    propertiesSPtr_->FileId = fileId;
}

//reserved for openAsync
ValueCheckpointFile::ValueCheckpointFile(
    /* [in] */ KString& filename,
    /* [in] */ KBlockFile & file,
    /* [in] */ StoreTraceComponent & traceComponent) :
    filenameSPtr_(&filename),
    fileSPtr_(&file),
    traceComponent_(&traceComponent)
{
    StreamPool::StreamFactoryType fileStreamFactoryDelegate;
    fileStreamFactoryDelegate.Bind(this, &ValueCheckpointFile::CreateFileStreamAsync);
    ktl::StatusCode status = StreamPool::Create(fileStreamFactoryDelegate, GetThisAllocator(), streamPool_);
    if (!ktl::status::succeeded(status))
    {
        this->SetConstructorStatus(status);
        return;
    }

    status = ValueCheckpointFileProperties::Create(GetThisAllocator(), propertiesSPtr_);
    if (!ktl::status::succeeded(status))
    {
        this->SetConstructorStatus(status);
    }
}

ValueCheckpointFile::~ValueCheckpointFile()
{
}

//reserved for openAsync
ktl::StatusCode
ValueCheckpointFile::Create(
    /* [in] */ StoreTraceComponent & traceComponent,
    /* [in] */ KString& filename,
    /* [in] */ KBlockFile & file,
    /* [in] */ KAllocator& allocator,
    /* [out] */ ValueCheckpointFile::SPtr& result)
{
    ktl::StatusCode status;

    SPtr output = _new(VALUECHECKPOINTFILE_TAG, allocator) ValueCheckpointFile(filename, file, traceComponent);

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}

ktl::StatusCode
ValueCheckpointFile::Create(
    /* [in] */ StoreTraceComponent & traceComponent,
    /* [in] */ KString& filename,
    /* [in] */ std::uint32_t fileId,
    /* [in] */ KBlockFile & file,
    /* [in] */ KAllocator& allocator,
    /* [out] */ ValueCheckpointFile::SPtr& result)
{
    ktl::StatusCode status;

    SPtr output = _new(VALUECHECKPOINTFILE_TAG, allocator) ValueCheckpointFile(filename, fileId, file, traceComponent);

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}

ktl::Awaitable<ValueCheckpointFile::SPtr> ValueCheckpointFile::CreateAsync(
    /* [in] */ StoreTraceComponent & traceComponent,
    /* [in] */ KString & filename,
    /* [in] */ KAllocator & allocator)
{
    KBlockFile::SPtr fileSPtr = nullptr;
    ValueCheckpointFile::SPtr checkpointFileSPtr = nullptr;
    try
    {
        fileSPtr = co_await ValueCheckpointFile::CreateBlockFileAsync(filename, allocator, KBlockFile::CreateDisposition::eOpenExisting);
        ktl::StatusCode status = ValueCheckpointFile::Create(traceComponent, filename, *fileSPtr, allocator, checkpointFileSPtr);
        Diagnostics::Validate(status);
    }
    catch (ktl::Exception const &)
    {
        if (checkpointFileSPtr != nullptr)
        {
            checkpointFileSPtr = nullptr;
        }

        if (fileSPtr != nullptr)
        {
            fileSPtr->Close();
        }

        throw;
    }

    co_return checkpointFileSPtr;
}

ktl::Awaitable<ValueCheckpointFile::SPtr> ValueCheckpointFile::CreateAsync(
    /* [in] */ StoreTraceComponent & traceComponent,
    /* [in] */ KString & filename,
    /* [in] */ std::uint32_t fileId,
    /* [in] */ KAllocator & allocator)
{
    KBlockFile::SPtr fileSPtr = nullptr;
    ValueCheckpointFile::SPtr checkpointFileSPtr = nullptr;
    try
    {
        fileSPtr = co_await ValueCheckpointFile::CreateBlockFileAsync(filename, allocator, KBlockFile::CreateDisposition::eOpenAlways);
        ktl::StatusCode status = ValueCheckpointFile::Create(traceComponent, filename, fileId, *fileSPtr, allocator, checkpointFileSPtr);
        Diagnostics::Validate(status);
    }
    catch (ktl::Exception const &)
    {
        if (checkpointFileSPtr != nullptr)
        {
            checkpointFileSPtr = nullptr;
        }

        if (fileSPtr != nullptr)
        {
            fileSPtr->Close();
        }

        throw;
    }

    co_return checkpointFileSPtr;
}

ktl::Awaitable<KSharedPtr<ValueCheckpointFile>> ValueCheckpointFile::OpenAsync(
    /* [in] */ KAllocator& allocator,
    /* [in] */ KString& filename,
    /* [in] */ StoreTraceComponent & traceComponent)
{
    StoreEventSource::Events->ValueCheckpointFileOpenAsync(traceComponent.PartitionId, traceComponent.TraceTag, ToStringLiteral(filename), L"starting");
    bool exists = StorageFile::Exists(filename.operator wchar_t const *());
    ASSERT_IFNOT(exists, "{0}: Expected Value Checkpoint file {1} to exist", traceComponent.AssertTag, ToStringLiteral(filename));

    KSharedPtr<ValueCheckpointFile> checkpointFileSPtr = nullptr;
    SharedException::CSPtr exception = nullptr;

    try
    {
        checkpointFileSPtr = co_await ValueCheckpointFile::CreateAsync(traceComponent, filename, allocator);
        co_await checkpointFileSPtr->ReadMetadataAsync();
        StoreEventSource::Events->ValueCheckpointFileOpenAsync(traceComponent.PartitionId, traceComponent.TraceTag, ToStringLiteral(filename), L"complete");
        co_return checkpointFileSPtr;
    }
    catch (ktl::Exception const& e)
    {
        // Ensure the checkpoint file get disposed quickly if we get an exception.
        exception = SharedException::Create(e, allocator);
    }

    if (checkpointFileSPtr != nullptr)
    {
        co_await checkpointFileSPtr->CloseAsync();
    }

    //clang compiler error, needs to assign before throw.
    auto ex = exception->Info;
    throw ex;

}


ktl::Awaitable<void> ValueCheckpointFile::FlushAsync(
    /* [in] */ ktl::io::KFileStream& fileStream,
    /* [in] */ SharedBinaryWriter& writer)
{
    // If there's any buffered keys in memory, flush them to disk first.
    ktl::io::KFileStream::SPtr fileStreamSPtr(&fileStream);
    SharedBinaryWriter::SPtr memoryBuffer(&writer);
    std::uint64_t size = fileStreamSPtr->GetPosition() + memoryBuffer->Position;

    if (memoryBuffer->Position > 0)
    {
        co_await FlushMemoryBufferAsync(*fileStreamSPtr, *memoryBuffer);
    }

    // Update the Properties for its ValuessHandle.
    BlockHandle::SPtr valuesHandleSPtr = nullptr;
    ktl::StatusCode status = BlockHandle::Create(0, size, GetThisAllocator(), valuesHandleSPtr);
    Diagnostics::Validate(status);
    propertiesSPtr_->ValuesHandle = *valuesHandleSPtr;

    // Write the Properties.
    BlockHandle::SPtr propertiesHandleSPtr = nullptr;
    FileBlock<ValueCheckpointFileProperties::SPtr>::SerializerFunc propfunc(propertiesSPtr_.RawPtr(), &ValueCheckpointFileProperties::Write);
    status = co_await FileBlock<ValueCheckpointFileProperties::SPtr>::WriteBlockAsync(*fileStreamSPtr, propfunc, GetThisAllocator(), ktl::CancellationToken::None, propertiesHandleSPtr);
    STORE_ASSERT(ktl::status::succeeded(status), "Error writing value checkpoint properties block. Status: {1}", status);

    // Write the Footer.
    status = FileFooter::Create(*propertiesHandleSPtr, FileVersion, GetThisAllocator(), footerSPtr_);
    Diagnostics::Validate(status);

    BlockHandle::SPtr blockHandleSPtr = nullptr;
    FileBlock<FileFooter::SPtr>::SerializerFunc footerFunc(footerSPtr_.RawPtr(), &FileFooter::Write);
    status = co_await FileBlock<FileFooter::SPtr>::WriteBlockAsync(*fileStreamSPtr, footerFunc, GetThisAllocator(), ktl::CancellationToken::None, blockHandleSPtr);
    STORE_ASSERT(ktl::status::succeeded(status), "Error writing value checkpoint file footer block. Status: {1}", status);

    // Finally, flush to disk.
    status = co_await fileStreamSPtr->FlushAsync();
    STORE_ASSERT(ktl::status::succeeded(status), "Error writing to disk. Status: {1}", status);
}


ktl::Awaitable<void> ValueCheckpointFile::FlushMemoryBufferAsync(
    /* [in] */ ktl::io::KFileStream& fileStream,
    /* [in] */ SharedBinaryWriter& writer)
{
    // The values are each individually checksummed, so we don't need to separately checksum the block being written.

    ktl::io::KFileStream::SPtr fileStreamSPtr(&fileStream);
    SharedBinaryWriter::SPtr memoryBufferSPtr(&writer);

    // Write to disk.
    KBuffer::SPtr bufferSPtr = memoryBufferSPtr->GetBuffer(0);
    std::uint32_t size = bufferSPtr->QuerySize();
    ktl::StatusCode status = co_await fileStreamSPtr->WriteAsync(*bufferSPtr, 0, size);
    STORE_ASSERT(ktl::status::succeeded(status), "Error writing to filestream. Status {1}", status);

    // Reset the memory buffer.
    memoryBufferSPtr->Position = 0;
}


ktl::Awaitable<void> ValueCheckpointFile::ReadMetadataAsync()
{
    ktl::io::KFileStream::SPtr filestreamSPtr = nullptr;
    KBlockFile::SPtr fileSPtr = nullptr;
    SharedException::CSPtr exception = nullptr;

    try
    {
        filestreamSPtr = co_await streamPool_->AcquireStreamAsync();

        std::int64_t size = filestreamSPtr->GetLength();
        const std::int64_t minimumSize = FileFooter::SerializedSize() + sizeof(std::uint64_t);
        STORE_ASSERT(size >= minimumSize, "Invalied ValueCheckpointFile size={1}", size);

        filestreamSPtr->SetPosition(size);

        // Read and validate the Footer section.  The footer is always at the end of the stream, minus space for the checksum.
        BlockHandle::SPtr footerHandleSPtr = nullptr;

        std::uint64_t offset = filestreamSPtr->GetPosition() - FileFooter::SerializedSize() - sizeof(std::uint64_t);
        ktl::StatusCode status = BlockHandle::Create(offset, FileFooter::SerializedSize(), GetThisAllocator(), footerHandleSPtr);
        Diagnostics::Validate(status);

        FileBlock<FileFooter::SPtr>::DeserializerFunc footerFunc(&FileFooter::Read);

        footerSPtr_ = co_await FileBlock<FileFooter::SPtr>::ReadBlockAsync(*filestreamSPtr, *footerHandleSPtr, footerFunc, GetThisAllocator(), ktl::CancellationToken::None);

        // Verify we know how to deserialize this version of the checkpoint file.
        if (footerSPtr_->Version != FileVersion)
        {
            throw ktl::Exception(STATUS_INTERNAL_DB_CORRUPTION); 
        }

        // Read and validate the Properties section.
        BlockHandle::SPtr propertiesHandleSPtr = footerSPtr_->PropertiesHandle;

        FileBlock<ValueCheckpointFileProperties::SPtr>::DeserializerFunc propFunc(&FilePropertySection::Read);

        propertiesSPtr_ = co_await FileBlock<ValueCheckpointFileProperties::SPtr>::ReadBlockAsync(
            *filestreamSPtr,
            *propertiesHandleSPtr,
            propFunc,
            GetThisAllocator(),
            ktl::CancellationToken::None);
    }
    catch (ktl::Exception const& e)
    {
        exception = SharedException::Create(e, GetThisAllocator());
    }

    if (filestreamSPtr != nullptr && filestreamSPtr->IsOpen())
    {
        co_await streamPool_->ReleaseStreamAsync(*filestreamSPtr);
        filestreamSPtr = nullptr;
    }

    if (fileSPtr != nullptr)
    {
        fileSPtr->Close();
    }

    if (exception!=nullptr)
    {
        //clang compiler error, needs to assign before throw.
        auto ex = exception->Info;
        throw ex;
    }
}

ktl::Awaitable<KBlockFile::SPtr> ValueCheckpointFile::CreateBlockFileAsync(
    /* [in] */ KString& filename,
    /* [in] */ KAllocator& allocator,
    /* [in] */ KBlockFile::CreateDisposition createType)
{
    KWString filePath(allocator, filename);

    ktl::StatusCode status;

    KBlockFile::SPtr fileSPtr = nullptr;
    KBlockFile::CreateOptions createOptions = static_cast<KBlockFile::CreateOptions>(KBlockFile::CreateOptions::eShareRead | KBlockFile::CreateOptions::eShareWrite | KBlockFile::CreateOptions::eInheritFileSecurity);

    try
    {
        status = co_await KBlockFile::CreateSparseFileAsync(
            filePath,
            false,
            createType,
            createOptions,
            fileSPtr,
            nullptr,
            allocator,
            VALUECHECKPOINTFILE_TAG);
        Diagnostics::Validate(status);
    }
    catch (ktl::Exception const &)
    {
        if (fileSPtr != nullptr)
        {
            fileSPtr->Close();
        }

        throw;
    }

    co_return fileSPtr;
}

//
// Create new filestream. This should be replaced by stream pool once have it.
//
ktl::Awaitable<ktl::io::KFileStream::SPtr> ValueCheckpointFile::CreateFileStreamAsync()
{
    ktl::io::KFileStream::SPtr filestreamSPtr = nullptr;
    ktl::StatusCode status = ktl::io::KFileStream::Create(filestreamSPtr, this->GetThisAllocator(), VALUECHECKPOINTFILE_TAG);
    Diagnostics::Validate(status);

    status = co_await filestreamSPtr->OpenAsync(*fileSPtr_);
    STORE_ASSERT(ktl::status::succeeded(status), "Error opening filestream: {1}", status);

    co_return filestreamSPtr;
}

ktl::Awaitable<void> ValueCheckpointFile::CloseAsync()
{
    co_await streamPool_->CloseAsync();
    if (fileSPtr_ != nullptr)
    {
        fileSPtr_->Close();
    }

    co_return;
}


