//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

module;
#include <cstdint>

module opensf.ktl.filestream;
import std;
import opensf.ktl.utf;
import opensf.ktl.trace;

using namespace ktl;
using namespace ktl::io;
using namespace ktl::kasync;
using namespace ktl::kservice;

KActivityId PtrToActivityId(void* ptr)
{
    return static_cast<KActivityId>(reinterpret_cast<std::uint64_t>(ptr));
}

std::uint64_t SafeCastToULONGLONG(/* [in] */ std::int64_t l)
{
    ktl::Invariant(l >= 0, "l >= 0");
    return static_cast<std::uint64_t>(l);
}

std::uint32_t SafeCastToULONG(/* [in] */ std::int64_t l)
{
    ktl::Invariant(l >= 0, "l >= 0");
    ktl::Invariant(l <= UINT32_MAX, "l <= UINT32_MAX");
    return static_cast<std::uint32_t>(l);
}

KFileStream::BufferState::BufferState(/* [in] */ std::uint32_t BufferSize, /* [in] */ KAllocator& Allocator)
  : _IsInitialized(false),
    _IsValid(true),
    _IsFlushNeeded(false),
    _FilePositionBase(0),
    _LowestWrittenOffset(0),
    _HighestWrittenOffset(0)
{
    if (BufferSize % KBlockFile::BlockSize != 0)
    {
        SetConstructorStatus(ktl::status::invalid_parameter);
        return;
    }

    KIoBuffer::SPtr ioBuffer;
    KIoBufferView::SPtr writeView;

    ktl::StatusCode status = KIoBuffer::CreateEmpty(ioBuffer, Allocator);

    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    std::uint32_t numBlocks = BufferSize / KBlockFile::BlockSize;

    for(std::uint32_t block = 0; block < numBlocks; block++)
    {
        KIoBufferElement::SPtr element;
        void* buffer;

        status = KIoBufferElement::CreateNew(KBlockFile::BlockSize, element, buffer, Allocator);

        if (!ktl::status::succeeded(status))
        {
            SetConstructorStatus(status);
            return;
        }

        ioBuffer->AddIoBufferElement(*element);
    }

    status = KIoBufferView::Create(writeView, Allocator);

    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    _IoBuffer = KIoBuffer::SPtr(std::move(ioBuffer));
    _IoView = KIoBufferView::SPtr(std::move(writeView));
}

ktl::StatusCode
KFileStream::BufferState::Create(
    /* [out] */ BufferState::UPtr& readerWriter,
    /* [in] */ std::uint32_t BufferSize,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag)
{
    ktl::StatusCode status;
    BufferState* output;
       
    readerWriter = nullptr;
       
    output = new (AllocationTag, Allocator) BufferState(BufferSize, Allocator);
       
    if (! output)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);
        return status;
    }
       
    if (! ktl::status::succeeded(output->Status()))
    {
        status = output->Status();
        _delete(output);
        return status;
    }
       
    readerWriter.reset(output);
    return ktl::status::success;
}

Awaitable<ktl::StatusCode> KFileStream::MoveBufferAsync(/* [in] */ std::int64_t FileOffset)
{
    ktl::Invariant(FileOffset >= 0, "FileOffset >= 0");
    ktl::Invariant(_BufferState != nullptr, "_BufferState != nullptr");

    ktl::StatusCode status = ktl::status::success;
    if (_BufferState->_IsFlushNeeded)
    {
        ktl::Invariant(_BufferState->_IsValid, "_BufferState->_IsValid");

        status = co_await FlushBufferAsync();

        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "FlushBufferAsync", status);
            co_return status;
        }
    }
    ktl::Invariant(!_BufferState->_IsFlushNeeded, "!_BufferState->_IsFlushNeeded"); // Flush must be called (if needed) before the buffer is invalidated

    _BufferState->_FilePositionBase = FileOffset - (FileOffset % KBlockFile::BlockSize);

    // If the buffer is being moved to a position >= EOF, no need to read any data.  Reads will still fail from this buffer
    // due to EOF so the user is protected against invalid reads.
    if (_BufferState->_FilePositionBase >= _CachedEOF)
    {
        _BufferState->_HighestWrittenOffset = 0;
        _BufferState->_LowestWrittenOffset = 0;
        _BufferState->_IsValid = true;
        _BufferState->_IsInitialized = true;

        co_return ktl::status::success;
    }
    
    ktl::Invariant(_BufferState->_FilePositionBase < _CachedEOF, "_BufferState->_FilePositionBase < _CachedEOF");

    std::int64_t eofRoundedUpToBlock;
    if (_CachedEOF % KBlockFile::BlockSize == 0)
    {
        eofRoundedUpToBlock = _CachedEOF;
    }
    else
    {
        eofRoundedUpToBlock = _CachedEOF + (KBlockFile::BlockSize - _CachedEOF % KBlockFile::BlockSize);
    }

    std::int64_t readSize = std::min<std::int64_t>(_BufferState->_IoBuffer->QuerySize(), eofRoundedUpToBlock - _BufferState->_FilePositionBase);
    _BufferState->_IoView->SetView(*_BufferState->_IoBuffer, 0, SafeCastToULONG(readSize));

    KDbgPrintfInformational(
        "Reading %lu bytes at position %lld into buffer, current eof=%lld, eofRoundedUpToBlock=%lld, fileOffset=%lld",
        _BufferState->_IoBuffer->QuerySize(),
        _BufferState->_FilePositionBase,
        _CachedEOF,
        eofRoundedUpToBlock,
        FileOffset);
    
    status = co_await _File->TransferAsync(
        KBlockFile::IoPriority::eForeground,
        KBlockFile::SystemIoPriorityHint::eNotDefined,
        KBlockFile::TransferType::eRead,
        _BufferState->_FilePositionBase,
        *_BufferState->_IoView);

    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWData(
            PtrToActivityId(this),
            "TransferAsync. CachedEOF: %llu, CachedFileMetadataEOF: %llu, Position: %llu, FilePositionBase: %llu",
            status,
            _CachedEOF,
            _CachedFileMetadataEOF,
            _Position,
            _BufferState->_FilePositionBase);

        std::int64_t actualEOF = -1;
        co_await _File->GetEndOfFileAsync(actualEOF, nullptr, nullptr);
        KDbgErrorWData(PtrToActivityId(this), "", 0, _File->QueryFileSize(), actualEOF, 0, 0);

        co_return status;
    }

    KDbgPrintf("Moved buffer to file position %lld", _BufferState->_FilePositionBase);

    _BufferState->_HighestWrittenOffset = 0;
    _BufferState->_LowestWrittenOffset = 0;
    _BufferState->_IsInitialized = true;
    _BufferState->_IsValid = true;

    co_return ktl::status::success;
}

Awaitable<ktl::StatusCode> KFileStream::ExtendFileSizeAndEOF(/* [in] */ std::int64_t potentialEOF)
{
    std::uint64_t fileSize = _File->QueryFileSize();
    ktl::DebugAssert([&] { return fileSize <= std::numeric_limits<std::int64_t>::max(); });
    if (_CachedFileMetadataEOF < potentialEOF || static_cast<std::int64_t>(_File->QueryFileSize()) < potentialEOF)
    {
        // KBlockFile will handle rounding to a block boundary
        ktl::StatusCode status = co_await _File->SetFileSizeAsync(potentialEOF + _FileLengthPadSize);
        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "SetFileSizeAsync", status);
            co_return status;
        }

        fileSize = _File->QueryFileSize();
        ktl::DebugAssert([&] { return fileSize <= std::numeric_limits<std::int64_t>::max(); });
        _CachedFileMetadataEOF = static_cast<std::int64_t>(_File->QueryFileSize()); // get the rounded value
    }

    co_return ktl::status::success;
}

// assumption: VDL/eof was already increased by the call to WriteAsync
Awaitable<ktl::StatusCode> KFileStream::FlushBufferAsync()
{
    ktl::StatusCode status = ktl::status::success;

    if (!_BufferState->_IsValid)
    {
        KDbgCheckpoint(PtrToActivityId(this), "FlushBufferAsync requested for invalidated buffer");
        co_return ktl::status::success;
    }

    if (!_BufferState->_IsFlushNeeded)
    {
        co_return ktl::status::success;
    }

    ktl::Invariant(_BufferState->_IsInitialized, "_BufferState->_IsInitialized");  // If a flush was needed, the buffer must have been initialized
    ktl::Invariant(_BufferState->_HighestWrittenOffset >= _BufferState->_LowestWrittenOffset,
        "_BufferState->_HighestWrittenOffset >= _BufferState->_LowestWrittenOffset");
    
    // round the written offsets to the nearest block
    std::uint32_t lowestBlockOffset = _BufferState->_LowestWrittenOffset - _BufferState->_LowestWrittenOffset % KBlockFile::BlockSize;
    std::uint32_t highestBlockOffset = _BufferState->_HighestWrittenOffset + (KBlockFile::BlockSize - _BufferState->_HighestWrittenOffset % KBlockFile::BlockSize);
    _BufferState->_IoView->SetView(*_BufferState->_IoBuffer, lowestBlockOffset, highestBlockOffset - lowestBlockOffset);

    status = co_await _File->TransferAsync(
        KBlockFile::IoPriority::eForeground,
        KBlockFile::SystemIoPriorityHint::eNotDefined,
        KBlockFile::eWrite,
        _BufferState->_FilePositionBase + lowestBlockOffset,
        *_BufferState->_IoView);

    if (!ktl::status::succeeded(status))
    {
        _IsFaulted = true;
        KDbgErrorWStatus(PtrToActivityId(this), "TransferAsync", status);
        co_return status;
    }

    _BufferState->_IsFlushNeeded = false;

    co_return ktl::status::success;
}

KFileStream::KFileStream()
    : _IsFaulted(false),
      _Position(0)
{
}

KFileStream::~KFileStream()
{
    _File = nullptr;
    _BufferState = nullptr;
}

ktl::StatusCode KFileStream::Create(SPtr& FileStream, KAllocator& Allocator, std::uint32_t AllocationTag)
{
    FileStream.Reset();
    SPtr output = new (AllocationTag, Allocator) KFileStream();
    if (!output)
    {
        KTraceOutOfMemory(0, ktl::status::insufficient_resources, nullptr, 0, 0);
        return ktl::status::insufficient_resources;
    }
    if (!ktl::status::succeeded(output->Status())) { return output->Status(); }
    FileStream = std::move(output);
    return ktl::status::success;
}

Awaitable<ktl::StatusCode> KFileStream::OpenAsync(
    /* [in] */ KBlockFile& File,
    /* [in][optional] */ std::uint32_t BufferSize,
    /* [in][optional] */ std::uint32_t FileLengthPadSize,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride)
{
    KDbgCheckpointInformational(PtrToActivityId(this), "OpenAsync");

    if (_File != nullptr)
    {
        // Open can only be called once.
        co_return ktl::status::sharing_violation;
    }

    ktl::StatusCode status;
    
    OpenAwaiter::SPtr awaiter;
    status = OpenAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this, 
        awaiter,
        ParentAsync,
        GlobalContextOverride);

    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "OpenAwaiter::Create", status);
        co_return status;
    }
    
    _File = &File;
    _BufferSize = BufferSize;
    _FileLengthPadSize = FileLengthPadSize;

    co_return co_await *awaiter;
}

void KFileStream::OnServiceOpen()
{
    KDbgCheckpointInformational(PtrToActivityId(this), "OnServiceOpen");
    SetDeferredCloseBehavior();

    OpenTask();
}

Task KFileStream::OpenTask()
{
    ktl::StatusCode status;

    KDbgPrintfInformational(
        "Opening KFileStream. Stream ptr: %llx File ptr: %llx Filename: %s",
        PtrToActivityId(this),
        PtrToActivityId(_File.RawPtr()),
        Utf16To8(_File->GetFileName()).c_str());

    std::int64_t eof;
    status = co_await _File->GetEndOfFileAsync(eof);
    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "_File->GetEndOfFileAsync", status);
        CompleteOpen(status);
        co_return;
    }

    _CachedEOF = eof;
    _CachedFileMetadataEOF = eof;

    CompleteOpen(ktl::status::success);
}

Awaitable<ktl::StatusCode> KFileStream::CloseAsync()
{
    KDbgCheckpointInformational(PtrToActivityId(this), "CloseAsync");

    ktl::StatusCode status;

    CloseAwaiter::SPtr awaiter;
    status = CloseAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this, 
        awaiter,
        nullptr,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "CloseAwaiter::Create", status);
        co_return status;
    }

    co_return co_await *awaiter;
}

void KFileStream::OnServiceClose()
{
    KDbgCheckpointInformational(PtrToActivityId(this), "OnServiceClose");
    CloseTask();
}

Task KFileStream::CloseTask()
{
    KDbgCheckpointInformational(PtrToActivityId(this), "CloseTask");

    ktl::StatusCode status;

    // "explicit" flush, will set EOF on-disk
    status = co_await InternalFlushAsync();
    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "InternalFlushAsync", status);
        CompleteClose(status);
        co_return;
    }

    _File = nullptr;
    _BufferState = nullptr;
    _Position = 0;

    CompleteClose(ktl::status::success);
}

std::int64_t KFileStream::GetPosition() const
{
    ktl::Invariant(_Position >= 0, "_Position >= 0");
    return _Position;
}

void KFileStream::SetPosition(/* [in] */ std::int64_t Position)
{
    ktl::Invariant(Position >= 0, "Position >= 0");
    ktl::Invariant(_Position >= 0, "_Position >= 0");
    _Position = Position;
}

std::int64_t KFileStream::GetLength() const
{
    return _CachedEOF;
}

ktl::StatusCode KFileStream::InvalidateForTruncate(/* [in] */ std::int64_t EndOfFile)
{
    ScopedServiceActivity activity{*this};
    if (!activity) { return K_STATUS_API_CLOSED; }

    if (_IsFaulted)
    {
        ktl::StatusCode status = ktl::status::unsuccessful;
        KDbgErrorWStatus(PtrToActivityId(this), "InvalidateForTruncate unavailable: stream in faulted state.", status);
        return status;
    }

    if (EndOfFile < 0)
    {
        KDbgErrorWData(
            PtrToActivityId(this),
            "EndOfFile must be nonnegative. EndOfFile: %lld",
            K_STATUS_OUT_OF_BOUNDS,
            EndOfFile,
            0,
            0,
            0);

        return ktl::status::invalid_parameter;
    }

    if (_BufferState != nullptr && _BufferState->_IsFlushNeeded)
    {
        KDbgErrorWData(
            PtrToActivityId(this),
            "Invalidation requested when unflushed writes are present. EndOfFile: %lld  FilePositionBase: %lld  LowestWrittenOffset: %lu  HighestWrittenOffset: %lu",
            ktl::status::invalid_state_transition,
            EndOfFile,
            _BufferState->_FilePositionBase,
            _BufferState->_LowestWrittenOffset,
            _BufferState->_HighestWrittenOffset);

        return ktl::status::invalid_state_transition;
    }

    if (_BufferState != nullptr)
    {
        std::int64_t bufferFilePosition = _BufferState->_FilePositionBase;
        std::int64_t bufferFilePositionEnd = bufferFilePosition + _BufferState->_IoBuffer->QuerySize();

        if ((EndOfFile >= bufferFilePosition && EndOfFile < bufferFilePositionEnd) // EndOfFile intersects with buffer
            || (EndOfFile < bufferFilePosition)) // EndOfFile is less than buffer
        {
            _BufferState->_IsValid = false;
        }
    }

    _CachedEOF = EndOfFile;
    _CachedFileMetadataEOF = EndOfFile;

    return ktl::status::success;
}

ktl::StatusCode KFileStream::InvalidateForWrite(/* [in] */ std::int64_t FilePosition, /* [in] */ std::int64_t Count)
{
    ScopedServiceActivity activity{*this};
    if (!activity) { return K_STATUS_API_CLOSED; }

    if (_IsFaulted)
    {
        ktl::StatusCode status = ktl::status::unsuccessful;
        KDbgErrorWStatus(PtrToActivityId(this), "InvalidateForWrite unavailable: stream in faulted state.", status);
        return status;
    }

    if (FilePosition < 0)
    {
        KDbgErrorWData(
            PtrToActivityId(this),
            "FilePosition must be nonnegative. FilePosition: %lld",
            K_STATUS_OUT_OF_BOUNDS,
            FilePosition,
            0,
            0,
            0);

        return ktl::status::invalid_parameter_1;
    }

    if (Count <= 0)
    {
        KDbgErrorWData(
            PtrToActivityId(this), 
            "Count must be nonnegative and nonzero. Count: %lld",
            K_STATUS_OUT_OF_BOUNDS,
            Count,
            0,
            0,
            0);

        return ktl::status::invalid_parameter_2;
    }

    if (_BufferState != nullptr && _BufferState->_IsFlushNeeded)
    {
        KDbgErrorWData(
            PtrToActivityId(this),
            "Invalidation requested when unflushed writes are present. FilePosition: %lld  FilePositionBase: %lld  LowestWrittenOffset: %lu  HighestWrittenOffset: %lu",
            ktl::status::invalid_state_transition,
            FilePosition,
            _BufferState->_FilePositionBase,
            _BufferState->_LowestWrittenOffset,
            _BufferState->_HighestWrittenOffset);

        return ktl::status::invalid_state_transition;
    }

    // assumption: Invalidate is only called after a successful EXPLICITLY flushed 
    // (via Flush or Close) write to the file, which (if it went past EOF) would have updated the file's metadata with the exact (correct) EOF
    std::int64_t potentialNewEof = FilePosition + Count;
    if (potentialNewEof > _CachedEOF)
    {
        _CachedEOF = potentialNewEof;
    }
    if (potentialNewEof > _CachedFileMetadataEOF)
    {
        _CachedFileMetadataEOF = potentialNewEof;
    }

    if (_BufferState != nullptr)
    {
        std::int64_t filePositionEnd = FilePosition + Count;
        std::int64_t bufferFilePosition = _BufferState->_FilePositionBase;
        std::int64_t bufferFilePositionEnd = bufferFilePosition + _BufferState->_IoBuffer->QuerySize();

        if ((FilePosition >= bufferFilePosition && FilePosition < bufferFilePositionEnd) // FilePosition intersects with buffer
            || (filePositionEnd >= bufferFilePosition && filePositionEnd < bufferFilePositionEnd) // filePositionEnd intersects with buffer
            || (FilePosition <= bufferFilePosition && filePositionEnd >= bufferFilePositionEnd)) // write spans buffer
        {
            _BufferState->_IsValid = false;
        }
    }

    return ktl::status::success;
}

Awaitable<ktl::StatusCode> KFileStream::ReadAsync(
    /* [in] */ KBuffer& Buffer,
    /* [out] */ std::uint32_t& BytesRead,
    /* [in] */ std::uint32_t OffsetIntoBuffer,
    /* [in] */ std::uint32_t Count)
{
    ScopedServiceActivity activity{*this};
    if (!activity) { co_return K_STATUS_API_CLOSED; }

    KDbgPrintfInformational("ReadAsync offset=%lu count=%lu position=%lld", OffsetIntoBuffer, Count, _Position);

    ktl::StatusCode status;

    BytesRead = 0;

    if (_IsFaulted)
    {
        status = ktl::status::unsuccessful;
        KDbgErrorWStatus(PtrToActivityId(this), "ReadAsync unavailable: stream in faulted state.", status);
        co_return status;
    }

    if (_BufferState == nullptr)
    {
        status = BufferState::Create(_BufferState, _BufferSize, GetThisAllocator(), GetThisAllocationTag());
        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "BufferState::Create", status);
            co_return status;
        }
    }

    if (OffsetIntoBuffer >= Buffer.QuerySize())
    {
        co_return ktl::status::invalid_parameter_2;
    }

    // if count > the rest of the space in the buffer, fill the rest of the buffer
    Count = std::min(Count, Buffer.QuerySize() - OffsetIntoBuffer);

    if (Count == 0)
    {
        Count = Buffer.QuerySize() - OffsetIntoBuffer;
    }

    if (_Position >= _CachedEOF)
    {
        KDbgPrintf(
            "Read requested >= EOF.  Reading 0 bytes.  File position: %lld, EOF: %lld",
            _Position,
            _CachedEOF);

        co_return ktl::status::success;
    }

    // if read would extend past EOF, only read until EOF
    if (_CachedEOF < _Position + Count)
    {
        std::uint32_t oldCount = Count;
        ktl::Invariant(_Position < _CachedEOF, "_Position < _CachedEOF");
        Count = SafeCastToULONG(_CachedEOF - _Position);
        KDbgPrintf(
            "Reading up to EOF since the full read could not be served.  EOF: %lld, Old Count: %lu, New Count: %lu",
            _CachedEOF,
            oldCount,
            Count);
    }

    // If the buffer has been invalidated or has not been initialized, read from disk
    if (!_BufferState->_IsValid || !_BufferState->_IsInitialized)
    {
        ktl::Invariant(!_BufferState->_IsFlushNeeded, "!_BufferState->_IsFlushNeeded");

        status = co_await MoveBufferAsync(_Position);

        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "MoveBufferAsync", status);
            co_return status;
        }
    }

    // Flush if necessary to prevent reading unflushed writes
    if (_BufferState->_IsFlushNeeded)
    {
        ktl::Invariant(_BufferState->_IsValid, "_BufferState->_IsValid");

        status = co_await FlushBufferAsync();

        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "FlushBufferAsync", status);
            co_return status;
        }
    }

    if (_Position < _BufferState->_FilePositionBase)
    {
        // Out of range (read a position less than the lowest position)

        status = co_await MoveBufferAsync(_Position);

        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "MoveBufferAsync", status);
            co_return status;
        }
    }

    std::int64_t potentialBufferOffset;
    std::uint32_t actualBufferOffset;
    std::uint32_t bytesRead = 0;
    std::byte* outPtr = static_cast<std::byte*>(Buffer.GetBuffer()) + OffsetIntoBuffer;

    while (bytesRead < Count)
    {
        ktl::DebugAssert([&] { return (_Position + bytesRead) >= 0; });
        ktl::DebugAssert([&] { return (_Position + bytesRead) >= _BufferState->_FilePositionBase; });

        potentialBufferOffset = (_Position + bytesRead) - _BufferState->_FilePositionBase;

        ktl::DebugAssert([&] { return potentialBufferOffset >= 0; });

        if (potentialBufferOffset >= _BufferState->_IoBuffer->QuerySize())
        {
            // Out of range (next read position is beyond the end of the current buffer)

            status = co_await MoveBufferAsync(_BufferState->_FilePositionBase + potentialBufferOffset);

            if (!ktl::status::succeeded(status))
            {
                KDbgErrorWStatus(PtrToActivityId(this), "MoveBufferAsync", status);
                co_return status;
            }

            ktl::Invariant((_Position + bytesRead) >= _BufferState->_FilePositionBase,
                "(_Position + bytesRead) >= _BufferState->_FilePositionBase");
            actualBufferOffset = SafeCastToULONG((_Position + bytesRead) - _BufferState->_FilePositionBase);
        }
        else
        {
            actualBufferOffset = SafeCastToULONG(potentialBufferOffset);
        }
        ktl::Invariant(actualBufferOffset < _BufferState->_IoBuffer->QuerySize(),
            "actualBufferOffset < _BufferState->_IoBuffer->QuerySize()");

        // File size was checked above, so we won't be reading invalid data (Count - bytesRead will hit 0 before a filePosition >= EOF will be reached in the buffer)
        std::uint32_t toRead = std::min(_BufferState->_IoBuffer->QuerySize() - actualBufferOffset, Count - bytesRead);
        ktl::Invariant(toRead > 0, "toRead > 0");

        bool res = KIoBufferStream::CopyFrom(*_BufferState->_IoBuffer, actualBufferOffset, toRead, outPtr + bytesRead);

        if (!res)
        {
            KDbgErrorWStatus(PtrToActivityId(this), "KIoBufferStream::CopyFrom", ktl::status::unsuccessful);
            co_return ktl::status::unsuccessful;
        }

        bytesRead += toRead;
    }

    BytesRead = bytesRead;
    _Position += BytesRead;

    co_return ktl::status::success;
}

Awaitable<ktl::StatusCode> KFileStream::ReadAsync(/* [out] */ KIoBuffer& Buffer)
{
    ScopedServiceActivity activity{*this};
    if (!activity) { co_return K_STATUS_API_CLOSED; }

    ktl::StatusCode status;

    if (_IsFaulted)
    {
        status = ktl::status::unsuccessful;
        KDbgErrorWStatus(PtrToActivityId(this), "ReadAsync unavailable: stream in faulted state.", status);
        co_return status;
    }

    if (_Position >= _CachedEOF)
    {
        status = ktl::status::end_of_file;
        KDbgErrorWData(
            PtrToActivityId(this),
            "Block-aligned read requested beyond EOF.  Position: %lld  EOF: %lld",
            status,
            _Position,
            _CachedEOF,
            0,
            0);

        co_return status;
    }

    // flush if necessary
    if (_BufferState != nullptr)
    {
        status = co_await FlushBufferAsync();

        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "FlushBufferAsync", status);
            co_return status;
        }
    }

    status = co_await _File->TransferAsync(
        KBlockFile::IoPriority::eForeground,
        KBlockFile::SystemIoPriorityHint::eNotDefined,
        KBlockFile::TransferType::eRead,
        _Position,
        Buffer);

    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "File->TransferAsync", status);
        co_return status;
    }

    _Position += Buffer.QuerySize();

    co_return ktl::status::success;
}

Awaitable<ktl::StatusCode> KFileStream::WriteAsync(
    /* [in] */ KBuffer const & Buffer,
    /* [in] */ std::uint32_t OffsetIntoBuffer,
    /* [in] */ std::uint32_t Count)
{
    ScopedServiceActivity activity{*this};
    if (!activity) { co_return K_STATUS_API_CLOSED; }

    KDbgPrintfInformational("WriteAsync offset=%lu count=%lu position=%lld", OffsetIntoBuffer, Count, _Position);

    ktl::StatusCode status;

    if (_IsFaulted)
    {
        status = ktl::status::unsuccessful;
        KDbgErrorWStatus(PtrToActivityId(this), "WriteAsync unavailable: stream in faulted state.", status);
        co_return status;
    }

    if (_BufferState == nullptr)
    {
        status = BufferState::Create(_BufferState, _BufferSize, GetThisAllocator(), GetThisAllocationTag());
        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "BufferState::Create", status);
            co_return status;
        }
    }

    if (Buffer.QuerySize() < OffsetIntoBuffer + Count)
    {
        KDbgPrintfInformational(
            "Write length is larger than buffer span provided.  Write length: %lu, OffsetIntoBuffer: %lu, Buffer length: %lu, Span length: %lu",
            Count,
            OffsetIntoBuffer,
            Buffer.QuerySize(),
            Buffer.QuerySize() - OffsetIntoBuffer);

        co_return ktl::status::buffer_too_small;
    }

    if (Count == 0)
    {
        Count = Buffer.QuerySize() - OffsetIntoBuffer;
        KDbgPrintfInformational("Count provided == 0, the rest of the buffer will be considered as the length.  Read length: %lu", Count);
    }

    ktl::Invariant(Count > 0, "Count > 0");

    if (_Position < _BufferState->_FilePositionBase)
    {
        // Out of range (read a position less than the lowest position)

        status = co_await MoveBufferAsync(_Position);

        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "MoveBufferAsync", status);
            co_return status;
        }
    }

    // If the buffer has been invalidated, re-read from disk before writing
    if (!_BufferState->_IsValid || !_BufferState->_IsInitialized)
    {
        ktl::Invariant(!_BufferState->_IsFlushNeeded, "!_BufferState->_IsFlushNeeded");

        status = co_await MoveBufferAsync(_Position);

        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "MoveBufferAsync", status);
            co_return status;
        }
    }

    // Extend filesize/eof if necessary
    std::int64_t potentialEOF = _Position + Count;
    status = co_await ExtendFileSizeAndEOF(potentialEOF);
    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "ExtendFileSizeAndEOF", status);
        co_return status;
    }

    std::int64_t oldEOF = _CachedEOF;
    _CachedEOF = std::max(_CachedEOF, _Position + Count); // Optimistically update the cached EOF since the new value is needed in MoveBufferAsync.  If there is a failure, set back to the previous value

    std::uint32_t myBufferOffset;
    std::uint32_t bytesWritten = 0;
    const std::byte* inPtr = static_cast<const std::byte*>(Buffer.GetBuffer()) + OffsetIntoBuffer;

    while (bytesWritten < Count)
    {
        myBufferOffset = SafeCastToULONG((_Position + bytesWritten) - _BufferState->_FilePositionBase);
        if (myBufferOffset >= _BufferState->_IoBuffer->QuerySize())
        {
            // Out of range (next write position is beyond the end of the current buffer)

            status = co_await MoveBufferAsync(_BufferState->_FilePositionBase + myBufferOffset); // will flush if necessary

            if (!ktl::status::succeeded(status))
            {
                KDbgErrorWStatus(PtrToActivityId(this), "MoveBufferAsync", status);
                _CachedEOF = oldEOF;
                co_return status;
            }

            ktl::Invariant(_BufferState->_FilePositionBase <= _Position + bytesWritten,
                "_BufferState->_FilePositionBase <= _Position + bytesWritten");
            myBufferOffset = SafeCastToULONG((_Position + bytesWritten) - _BufferState->_FilePositionBase);
        }
        
        ktl::Invariant(myBufferOffset < _BufferState->_IoBuffer->QuerySize(),
            "myBufferOffset < _BufferState->_IoBuffer->QuerySize()");

        std::uint32_t toWrite = std::min(_BufferState->_IoBuffer->QuerySize() - myBufferOffset, Count - bytesWritten);
        ktl::Invariant(toWrite > 0, "toWrite > 0");

        bool res = KIoBufferStream::CopyTo(*_BufferState->_IoBuffer, myBufferOffset, toWrite, inPtr + bytesWritten);

        if (!res)
        {
            status = K_STATUS_OUT_OF_BOUNDS;
            KDbgErrorWStatus(PtrToActivityId(this), "KIoBufferStream::CopyTo", status);
            _CachedEOF = oldEOF;
            co_return ktl::status::unsuccessful;
        }

        if (myBufferOffset < _BufferState->_LowestWrittenOffset)
        {
            _BufferState->_LowestWrittenOffset = myBufferOffset;
        }

        if (myBufferOffset + toWrite - 1 > _BufferState->_HighestWrittenOffset)
        {
            _BufferState->_HighestWrittenOffset = myBufferOffset + toWrite - 1;
        }

        bytesWritten += toWrite;
        _BufferState->_IsFlushNeeded = true;
    }

    _Position += Count;

    co_return ktl::status::success;
}

Awaitable<ktl::StatusCode> KFileStream::WriteAsync(/* [in] */ KIoBuffer& Buffer)
{
    ScopedServiceActivity activity{*this};
    if (!activity) { co_return K_STATUS_API_CLOSED; }

    ktl::StatusCode status = ktl::status::success;

    if (_IsFaulted)
    {
        status = ktl::status::unsuccessful;
        KDbgErrorWStatus(PtrToActivityId(this), "WriteAsync unavailable: stream in faulted state.", status);
        co_return status;
    }

    // flush if necessary
    if (_BufferState != nullptr)
    {
        status = co_await FlushBufferAsync();

        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "FlushBufferAsync", status);
            co_return status;
        }
    }

    // Extend filesize/eof if necessary
    std::int64_t potentialEOF = _Position + Buffer.QuerySize();
    status = co_await ExtendFileSizeAndEOF(potentialEOF);
    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "ExtendFileSizeAndEOF", status);
        co_return status;
    }

    status =  co_await _File->TransferAsync(
        KBlockFile::IoPriority::eForeground,
        KBlockFile::SystemIoPriorityHint::eNotDefined,
        KBlockFile::eWrite,
        _Position,
        Buffer);

    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "File->TransferAsync", status);
        co_return status;
    }

    // invalidate if necessary since this write did not touch the buffer.  Implicitly updates the cached EOF if necessary
    status = InvalidateForWrite(_Position, Buffer.QuerySize());

    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "InvalidateForWrite", status);
        co_return status;
    }

    _Position += Buffer.QuerySize();
    ktl::DebugAssert([&] { return _CachedEOF >= _Position; }); // _CachedEOF was updated, if necessary, by InvalidateForWrite

    co_return ktl::status::success;
}

Awaitable<ktl::StatusCode> KFileStream::FlushAsync()
{
    ScopedServiceActivity activity{*this};
    if (!activity) { co_return K_STATUS_API_CLOSED; }

    KDbgPrintfInformational("FlushAsync");

    ktl::StatusCode status;

    if (_IsFaulted)
    {
        status = ktl::status::unsuccessful;
        KDbgErrorWStatus(PtrToActivityId(this), "FlushAsync unavailable: stream in faulted state.", status);
        co_return status;
    }

    co_return co_await InternalFlushAsync();
}

Awaitable<ktl::StatusCode> KFileStream::InternalFlushAsync()
{
    ktl::StatusCode status;

    if (_BufferState != nullptr)
    {
        status = co_await FlushBufferAsync();

        if (!ktl::status::succeeded(status))
        {
            ktl::DebugAssert([&] { return _IsFaulted == true; });
            KDbgErrorWStatus(PtrToActivityId(this), "FlushBufferAsync", status);
            co_return status;
        }
    }

    // If the file was opened with writethrough disabled, it needs to be flushed here to ensure all writes are flushed to disk.
    // NOTE: To meet any guarantees about what is on disk at any particular time, we only support devices (+ virtualized devices)
    // which support correctly implemented FUA and flush, and OS configurations which write-through using FUA.
    if (!_File->IsWriteThrough())
    {
        status = co_await _File->FlushAsync();
        if (!ktl::status::succeeded(status))
        {
            _IsFaulted = true;
            KDbgErrorWStatus(PtrToActivityId(this), "KBlockFile::FlushAsync", status);
            co_return status;
        }
    }

    if (_CachedFileMetadataEOF != _CachedEOF)
    {
        status = co_await _File->SetEndOfFileAsync(_CachedEOF, nullptr, nullptr);

        if (!ktl::status::succeeded(status))
        {
            _IsFaulted = true;
            KDbgErrorWStatus(PtrToActivityId(this), "SetEndOfFileAsync", status);
            co_return status;
        }

        _CachedFileMetadataEOF = _CachedEOF;
    }

    co_return ktl::status::success; // If no unaligned writes have been performed, flush is a no-op
}
