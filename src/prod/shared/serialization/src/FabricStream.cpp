// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <Serialization.h>

using namespace Serialization;


NTSTATUS FabricStream::Create(__out IFabricStream ** outPtr, ULONG maxGrowBy)
{
    FabricStream * ptr = _new (WF_SERIALIZATION_TAG, FabricSerializationCommon::GetPagedKtlAllocator()) FabricStream(maxGrowBy);
    *outPtr = nullptr;

    if (ptr == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS status = ptr->Status();

    if (NT_SUCCESS(status))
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

NTSTATUS FabricStream::Create(IFabricStream ** outPtr, KMemChannel::UPtr && byteStream, std::vector<FabricIOBuffer> extensionBuffers)
{
    *outPtr = nullptr;
    if (byteStream && !byteStream->Size() && extensionBuffers.empty()) { return STATUS_INTERNAL_ERROR; }
    FabricStream * ptr = _new (WF_SERIALIZATION_TAG, FabricSerializationCommon::GetPagedKtlAllocator()) FabricStream(std::move(byteStream), std::move(extensionBuffers));

    if (ptr == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS status = ptr->Status();

    if (NT_SUCCESS(status))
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

FabricStream::FabricStream(ULONG maxGrowBy)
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

FabricStream::FabricStream(KMemChannel::UPtr && byteStream, std::vector<FabricIOBuffer> && extensionBuffers)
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

NTSTATUS FabricStream::QueryInterface(
    __in  GUID &,
    __out VOID **Interface
    )
{
    *Interface = nullptr;

    return STATUS_SUCCESS;
}

LONG FabricStream::AddRef()
{
    return InterlockedIncrement(&RefCount_);
}

LONG FabricStream::Release()
{
    LONG result = InterlockedDecrement(&RefCount_);

    ASSERT(result >= 0);

    if (result == 0)
    {
        _delete(this);
    }

    return result;
}

NTSTATUS FabricStream::WriteBytes(__in ULONG size, __in VOID const * source)
{       
    NTSTATUS status = this->byteStream_->Write(size, source);

    // TODO: if status failed, return converted error

    return status;
}

NTSTATUS FabricStream::WriteBytesNoCopy(__in ULONG size, __in VOID const * source)
{
    try { extensionBuffers_.emplace_back(static_cast<UCHAR*>(const_cast<VOID*>(source)), size); }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    return STATUS_SUCCESS;
}

NTSTATUS FabricStream::ReadBytes(__in ULONG size, __out VOID * destination)
{
    ULONG actuallyRead;
    NTSTATUS status = this->byteStream_->Read(size, destination, &actuallyRead);

    // TODO: if status failed, return converted error

    if (actuallyRead != size)
    {
        return K_STATUS_COULD_NOT_READ_STREAM;
        // TODO: stream not long enough, return error
    }

    return status;
}

NTSTATUS FabricStream::ReadBytesNoCopy(__in ULONG index, __out FabricIOBuffer & buffer)
{
    if (index < extensionBuffers_.size())
    {
        buffer = this->extensionBuffers_[index];

        return STATUS_SUCCESS;
    }

    return K_STATUS_NO_MORE_EXTENSION_BUFFERS;
}

_Use_decl_annotations_
NTSTATUS FabricStream::GetAllBuffers(FabricIOBuffer* bufferArray, size_t& count) const
{
    auto required = byteStream_->GetBlockCount() + extensionBuffers_.size();
    if (count < required)
    {
        count = required;
        return K_STATUS_BUFFER_TOO_SMALL;
    }

    size_t outputIdx = 0;
    for (ULONG i = 0; i < byteStream_->GetBlockCount(); ++i)
    {
        KMemRef memRef;
        NTSTATUS status = byteStream_->GetBlock(i, memRef);
        if (!NT_SUCCESS(status)) return status;

        bufferArray[outputIdx].buffer = (UCHAR*)(memRef._Address);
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

NTSTATUS FabricStream::GetNextBuffer(__out FabricIOBuffer & buffer, __out bool & isExtensionData)
{
    buffer.Clear();

    if (!this->cursorOnExtensionData_)
    {
        KMemRef memoryReference;

        if (this->regularDataCursor_ < this->byteStream_->GetBlockCount())
        {
            NTSTATUS status = this->byteStream_->GetBlock(this->regularDataCursor_, memoryReference);

            ++this->regularDataCursor_;

            if (NT_SUCCESS(status))
            {
                buffer.buffer = static_cast<UCHAR*>(memoryReference._Address);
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

NTSTATUS FabricStream::Seek(__in ULONG position)
{
    NTSTATUS status = this->byteStream_->SetCursor(position, KMemChannel::eFromBegin);

    // TODO: check and filter error

    return status;
}

NTSTATUS FabricStream::SeekToEnd()
{
    NTSTATUS status = this->byteStream_->SetCursor(0, KMemChannel::eBeforeEnd);
    // TODO: remove this, don't think it is needed

    return status;
}

ULONG FabricStream::get_Position() const
{
    return this->byteStream_->GetCursor();
}

ULONG FabricStream::Size() const
{
    return this->byteStream_->Size();
}

NTSTATUS FabricStream::AddCompletionCallback(__in FabricCompletionCallback completionCallback, __in VOID * state)
{
    try { completionCallbacks_.push_back({completionCallback, state}); }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    return STATUS_SUCCESS;
}

//NTSTATUS FabricStream::AddCompletionCallback(IFabricCompletionCallback const & completionCallback, void * state) const;

NTSTATUS FabricStream::InvokeCompletionCallbacks()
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
