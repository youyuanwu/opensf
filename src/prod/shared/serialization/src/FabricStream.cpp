// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cassert>
#include <Serialization.h>

import std;

using namespace Serialization;


ktl::StatusCode FabricStream::Create(/* [out] */ IFabricStream ** outPtr, std::uint32_t maxGrowBy)
{
    FabricStream * ptr = _new (WF_SERIALIZATION_TAG, FabricSerializationCommon::GetPagedKtlAllocator()) FabricStream(maxGrowBy);
    *outPtr = nullptr;

    if (ptr == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    ktl::StatusCode status = ptr->Status();

    if (ktl::status::succeeded(status))
    {
        *outPtr = ptr;
    }
    else
    {
        _delete(ptr);
        ptr = nullptr;
    }

    return status;
}

ktl::StatusCode FabricStream::Create(/* [out] */ IFabricStream ** outPtr, /* [in] */ KMemChannel::UPtr && byteStream, /* [in] */ std::vector<FabricIOBuffer> extensionBuffers)
{
    *outPtr = nullptr;
    if (byteStream && !byteStream->Size() && extensionBuffers.empty()) { return STATUS_INTERNAL_ERROR; }
    FabricStream * ptr = _new (WF_SERIALIZATION_TAG, FabricSerializationCommon::GetPagedKtlAllocator()) FabricStream(std::move(byteStream), std::move(extensionBuffers));

    if (ptr == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    ktl::StatusCode status = ptr->Status();

    if (ktl::status::succeeded(status))
    {
        *outPtr = ptr;
    }
    else
    {
        _delete(ptr);
        ptr = nullptr;
    }

    return status;
}

FabricStream::FabricStream(std::uint32_t maxGrowBy)
    : byteStream_()
    , regularDataCursor_(0)
    , extensionDataCursor_(0)
    , RefCount_(1)
    , cursorOnExtensionData_(false)
{
    auto& allocator = FabricSerializationCommon::GetPagedKtlAllocator();
    byteStream_.reset(maxGrowBy == 0
        ? _new (WF_SERIALIZATION_TAG, allocator) KMemChannel(allocator, 128)
        : _new (WF_SERIALIZATION_TAG, allocator) KMemChannel(allocator, 128, 4096, maxGrowBy));
    SetConstructorStatus(byteStream_ ? byteStream_->Status() : STATUS_INSUFFICIENT_RESOURCES);
}

FabricStream::FabricStream(/* [in] */ KMemChannel::UPtr && byteStream, /* [in] */ std::vector<FabricIOBuffer> && extensionBuffers)
    : byteStream_(std::move(byteStream))
    , regularDataCursor_(0)
    , extensionDataCursor_(0)
    , RefCount_(1)
    , cursorOnExtensionData_(false)
    , extensionBuffers_(std::move(extensionBuffers))
{
    SetConstructorStatus(byteStream_ ? byteStream_->Status() : STATUS_INSUFFICIENT_RESOURCES);
}

FabricStream::~FabricStream()
{
}

ktl::StatusCode FabricStream::QueryInterface(
     /* [in] */ opensf::guid &,
    /* [out] */ void **Interface
    )
{
    *Interface = nullptr;

    return STATUS_SUCCESS;
}

std::int32_t FabricStream::AddRef()
{
    return ++RefCount_;
}

std::int32_t FabricStream::Release()
{
    std::int32_t result = --RefCount_;

    assert(result >= 0);

    if (result == 0)
    {
        _delete(this);
    }

    return result;
}

ktl::StatusCode FabricStream::WriteBytes(/* [in] */ std::uint32_t size, /* [in] */ void const * source)
{       
    ktl::StatusCode status = this->byteStream_->Write(size, source);

    // TODO: if status failed, return converted error

    return status;
}

ktl::StatusCode FabricStream::WriteBytesNoCopy(/* [in] */ std::uint32_t size, /* [in] */ void const * source)
{
    try { extensionBuffers_.emplace_back(static_cast<std::uint8_t*>(const_cast<void*>(source)), size); }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    return STATUS_SUCCESS;
}

ktl::StatusCode FabricStream::ReadBytes(/* [in] */ std::uint32_t size, /* [out] */ void * destination)
{
    std::uint32_t actuallyRead;
    ktl::StatusCode status = this->byteStream_->Read(size, destination, &actuallyRead);

    // TODO: if status failed, return converted error

    if (actuallyRead != size)
    {
        return K_STATUS_COULD_NOT_READ_STREAM;
        // TODO: stream not long enough, return error
    }

    return status;
}

ktl::StatusCode FabricStream::ReadBytesNoCopy(/* [in] */ std::uint32_t index, /* [out] */ FabricIOBuffer & buffer)
{
    if (index < extensionBuffers_.size())
    {
        buffer = this->extensionBuffers_[index];

        return STATUS_SUCCESS;
    }

    return K_STATUS_NO_MORE_EXTENSION_BUFFERS;
}

ktl::StatusCode FabricStream::GetAllBuffers(FabricIOBuffer* bufferArray, size_t& count) const
{
    auto required = byteStream_->GetBlockCount() + extensionBuffers_.size();
    if (count < required)
    {
        count = required;
        return K_STATUS_BUFFER_TOO_SMALL;
    }

    size_t outputIdx = 0;
    for (std::uint32_t i = 0; i < byteStream_->GetBlockCount(); ++i)
    {
        KMemRef memRef;
        ktl::StatusCode status = byteStream_->GetBlock(i, memRef);
        if (!ktl::status::succeeded(status)) return status;

        bufferArray[outputIdx].buffer = (std::uint8_t*)(memRef._Address);
        bufferArray[outputIdx].length = memRef._Param;
        ++outputIdx;
    }

    for (auto const& buffer : extensionBuffers_)
    {
        bufferArray[outputIdx++] = buffer;
    }

    count = outputIdx;
    return STATUS_SUCCESS;
}

ktl::StatusCode FabricStream::GetNextBuffer(/* [out] */ FabricIOBuffer & buffer, /* [out] */ bool & isExtensionData)
{
    buffer.Clear();

    if (!this->cursorOnExtensionData_)
    {
        KMemRef memoryReference;

        if (this->regularDataCursor_ < this->byteStream_->GetBlockCount())
        {
            ktl::StatusCode status = this->byteStream_->GetBlock(this->regularDataCursor_, memoryReference);

            ++this->regularDataCursor_;

            if (ktl::status::succeeded(status))
            {
                buffer.buffer = static_cast<std::uint8_t*>(memoryReference._Address);
                buffer.length = memoryReference._Param;

                isExtensionData = false;
                return status;
            }
            else
            {
                return status;
            }
        }

        // done with regular buffers, return extension buffers
        this->cursorOnExtensionData_ = true;
    }

    if (extensionDataCursor_ < extensionBuffers_.size())
    {
        isExtensionData = true;

        buffer = this->extensionBuffers_[this->extensionDataCursor_];
        ++this->extensionDataCursor_;

        return STATUS_SUCCESS;
    }

    return K_STATUS_NO_MORE_EXTENSION_BUFFERS;
}

ktl::StatusCode FabricStream::Seek(/* [in] */ std::uint32_t position)
{
    ktl::StatusCode status = this->byteStream_->SetCursor(position, KMemChannel::eFromBegin);

    // TODO: check and filter error

    return status;
}

ktl::StatusCode FabricStream::SeekToEnd()
{
    ktl::StatusCode status = this->byteStream_->SetCursor(0, KMemChannel::eBeforeEnd);
    // TODO: remove this, don't think it is needed

    return status;
}

std::uint32_t FabricStream::get_Position() const
{
    return this->byteStream_->GetCursor();
}

std::uint32_t FabricStream::Size() const
{
    return this->byteStream_->Size();
}

ktl::StatusCode FabricStream::AddCompletionCallback(/* [in] */ FabricCompletionCallback completionCallback, /* [in] */ void * state)
{
    try { completionCallbacks_.push_back({completionCallback, state}); }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    return STATUS_SUCCESS;
}

//NTSTATUS FabricStream::AddCompletionCallback(IFabricCompletionCallback const & completionCallback, void * state) const;

ktl::StatusCode FabricStream::InvokeCompletionCallbacks()
{
    // A callback can register another callback for the next invocation.
    auto const callbackCount = completionCallbacks_.size();

    for (size_t i = 0; i < callbackCount; ++i)
    {
        _CallbackInfo info = this->completionCallbacks_[i];

        info.Invoke();
    }

    return STATUS_SUCCESS;
}
