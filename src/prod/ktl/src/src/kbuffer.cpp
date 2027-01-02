/*++

Module Name:

    kbuffer.cpp

Abstract:

    This file contains the user mode and kernel mode implementations of a KBuffer object.

Author:

    Norbert P. Kusters (norbertk) 7-Oct-2010

Environment:

    Kernel mode and User mode

Notes:

Revision History:

--*/

module;
#include <cstdint>

module opensf.ktl.buffers;
import std;

class KBufferStandard : public KBuffer
{
    friend class KBuffer;
    ~KBufferStandard() override;

    KBufferStandard(
        /* [in] */ std::uint32_t Size,
        /* [in] */ std::uint32_t AllocationTag
        );

    KBufferStandard(/* [in] */ KUniquePtr<std::byte>& AllocationToUse);

private:
    ktl::StatusCode
    SetSize(
        /* [in] */ std::uint32_t NewSize,
        /* [in] */ bool PreserveOldContents = false,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BUFFER
        ) override;

    void const *
    GetBuffer() const override;

    void*
    GetBuffer() override;

    std::uint32_t
    QuerySize() const override;

    void
    Zero() override;

    void
    Zero(
        /* [in] */ std::uint32_t Offset,
        /* [in] */ std::uint32_t Length
        ) override;

    void
    CopyFrom(
        /* [in] */ std::uint32_t TargetOffset,
        /* [in] */ KBuffer const & SourceBuffer,
        /* [in] */ std::uint32_t SourceOffset,
        /* [in] */ std::uint32_t Length
        ) override;

    ktl::StatusCode
    CloneFrom(
        /* [in] */ KBuffer const & SourceBuffer,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BUFFER
        ) override;        

    void
    Move(
        /* [in] */ std::uint32_t TargetOffset,
        /* [in] */ std::uint32_t SourceOffset,
        /* [in] */ std::uint32_t Length
        ) override;

    bool
    operator==(
        /* [in] */ KBuffer const & Right
        ) override;
        
    bool
    operator!=(
        /* [in] */ KBuffer const & Right
        ) override;

private:
    ktl::StatusCode
    Initialize(
        /* [in] */ std::uint32_t Size,
        /* [in] */ bool PreserveOldContents,
        /* [in] */ std::uint32_t AllocationTag
        );

private:
    std::uint32_t _Size = 0;
    std::uint32_t _MaxSize = 0;
    KUniquePtr<std::byte> _Content;
};


extern "C++" KBuffer::~KBuffer()
{
}

extern "C++" KBuffer::KBuffer()
{
}

KBufferStandard::~KBufferStandard() = default;

KBufferStandard::KBufferStandard(
    /* [in] */ std::uint32_t Size,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    SetConstructorStatus(Initialize(Size, false, AllocationTag));
}

KBufferStandard::KBufferStandard(/* [in] */ KUniquePtr<std::byte>& AllocationToUse)
    : _Content(std::move(AllocationToUse))
{
    if (_Content)
    {
        ktl::Invariant(&GetThisKtlSystem() == &KAllocatorSupport::GetAllocator(_Content.get()).GetKtlSystem(),
            "&GetThisKtlSystem() == &KAllocatorSupport::GetAllocator(_Content.get()).GetKtlSystem()");
        std::size_t allocatedSize = KAllocatorSupport::GetAllocatedSize(_Content.get());

        ktl::Invariant(allocatedSize <= UINT32_MAX, "allocatedSize <= UINT32_MAX");
        _MaxSize = (std::uint32_t)allocatedSize;
        _Size = _MaxSize;
    }
}

extern "C++" ktl::StatusCode
KBuffer::Create(
    /* [in] */ KUniquePtr<std::byte>& AllocationToUse,
    /* [out] */ KBuffer::SPtr& Buffer,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine creates a KBuffer of the requested from a supplied unique pointer and returns a smart pointer to it.

Arguments:

    AllocationToUse - Underlying memory to use for the newly created KBuffer. Underlying Raw pointer is Detach()ed from
                      the KUniquePtr<> supplied.

    Buffer          - Returns the newly created KBuffer.

    AllocationTag   - Supplies the allocation tag.

    Allocator       - Supplies the allocator.

Return Value:

    NTSTATUS

--*/

{
    Buffer = new (AllocationTag, Allocator) KBufferStandard(AllocationToUse);
    if (!Buffer) 
    {
        return ktl::status::insufficient_resources;
    }

    return ktl::status::success;
}



extern "C++" ktl::StatusCode
KBuffer::Create(
    /* [in] */ std::uint32_t Size,
    /* [out] */ KBuffer::SPtr& Buffer,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine creates a KBuffer of the requested size and returns a smart pointer to it.

Arguments:

    Size            - Supplies the needed size of the KBuffer.

    Buffer          - Returns the newly created KBuffer.

    AllocationTag   - Supplies the allocation tag.

    Allocator       - Supplies, optionally, the allocator.

Return Value:

    NTSTATUS

--*/

{
    KBuffer* buffer;
    ktl::StatusCode status;

    buffer = new (AllocationTag, Allocator) KBufferStandard(Size, AllocationTag);

    if (!buffer) {
        return ktl::status::insufficient_resources;
    }

    status = buffer->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(buffer);
        return status;
    }

    Buffer = buffer;

    return ktl::status::success;
}

extern "C++" ktl::StatusCode
KBuffer::CreateOrCopyFrom(
    /* [in][out] */ KBuffer::SPtr& TargetBuffer,
    /* [in] */ KBuffer const & SourceBuffer,
    /* [in] */ std::uint32_t SourceOffset,
    /* [in] */ std::uint32_t Length,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine creates a KBuffer that is a copy of the SourceBuffer in the range of [SourceOffset, SourceOffset + Length].
    If TargetBuffer does not exist, it is created first. Otherwise, its size is set to Length.
    Then TargetBuffer is populated with data from SourceBuffer.

Arguments:

    TargetBuffer    - Returns the populated KBuffer.

    SourceBuffer    - Supplies the source buffer.

    SourceOffset    - Supplies the offset in the source buffer in bytes.

    Length          - Supplies the number of bytes to copy.

    AllocationTag   - Supplies the allocation tag.

    Allocator       - Supplies, optionally, the allocator.

Return Value:

    NTSTATUS

--*/

{
    ktl::StatusCode status = ktl::status::success;

    if (!TargetBuffer) {
        status = KBuffer::Create(Length, TargetBuffer, Allocator, AllocationTag);
    } else {
        status = TargetBuffer->SetSize(Length, false, AllocationTag);
    }

    if (!ktl::status::succeeded(status)) {
        return status;
    }

    ktl::DebugAssert([&] { return static_cast<bool>(TargetBuffer); });
    TargetBuffer->CopyFrom(0, SourceBuffer, SourceOffset, Length);

    return status;
}

extern "C++" ktl::StatusCode
KBuffer::CreateOrCopy(
    /* [in][out] */ KBuffer::SPtr& TargetBuffer,
    /* [in][optional] */ KBuffer const * SourceBuffer,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    ktl::StatusCode status = ktl::status::success;

    if (SourceBuffer) {
        status = CreateOrCopy(TargetBuffer, SourceBuffer->GetBuffer(), SourceBuffer->QuerySize(), Allocator, AllocationTag);
    } else if (TargetBuffer) {
        status = TargetBuffer->SetSize(0);
    }

    return status;
}

extern "C++" ktl::StatusCode
KBuffer::CreateOrCopy(
    /* [in][out] */ KBuffer::SPtr& TargetBuffer,
    /* [in][byte_count(SourceBufferSize)] */ const void* SourceBuffer,
    /* [in] */ std::uint32_t SourceBufferSize,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine copies the given raw string of bytes to the given target buffer, setting the target buffer size to exactly
    the size of the given raw string.  If the target buffer doesn't exist, it is created.

Arguments:

    TargetBuffer    - Supplies the target buffer.

    SourceBuffer    - Supplies the source buffer.

    SourceBufferSize    - Supplies the source buffer size, in bytes.

    Allocator           - Supplies the allocator.

    AllocationTag       - Supplies the allocation tag.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES

    STATUS_SUCCESS

--*/

{
    ktl::StatusCode status;

    if (TargetBuffer) {
        status = TargetBuffer->SetSize(SourceBufferSize, false, AllocationTag);
    } else {
        if (SourceBufferSize) {
            status = KBuffer::Create(SourceBufferSize, TargetBuffer, Allocator, AllocationTag);
        } else {
            status = ktl::status::success;
        }
    }

    if (!ktl::status::succeeded(status)) {
        return status;
    }

    if (SourceBufferSize) {
        KMemCpySafe(TargetBuffer->GetBuffer(), SourceBufferSize, SourceBuffer, SourceBufferSize);
    }

    return ktl::status::success;
}

ktl::StatusCode
KBufferStandard::SetSize(
    /* [in] */ std::uint32_t NewSize,
    /* [in] */ bool PreserveOldContents,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    return Initialize(NewSize, PreserveOldContents, AllocationTag);
}

void const *
KBufferStandard::GetBuffer() const
{
    return _Content.get();
}

void*
KBufferStandard::GetBuffer()
{
    return _Content.get();
}

std::uint32_t
KBufferStandard::QuerySize() const
{
    return _Size;
}

void
KBufferStandard::Zero()
{
    if (_Size) {
        std::memset(_Content.get(), 0, _Size);
    }
}

void
KBufferStandard::Zero(
    /* [in] */ std::uint32_t Offset,
    /* [in] */ std::uint32_t Length
    )
{
    ktl::Invariant(Offset <= _Size, "Offset <= _Size");
    ktl::Invariant(_Size - Offset >= Length, "_Size - Offset >= Length");
    if (Length) {
        std::memset(_Content.get() + Offset, 0, Length);
    }
}

void
KBufferStandard::CopyFrom(
    /* [in] */ std::uint32_t TargetOffset,
    /* [in] */ KBuffer const & SourceBuffer,
    /* [in] */ std::uint32_t SourceOffset,
    /* [in] */ std::uint32_t Length
    )
{
    ktl::Invariant(TargetOffset <= _Size, "TargetOffset <= _Size");
    ktl::Invariant(_Size - TargetOffset >= Length, "_Size - TargetOffset >= Length");
    ktl::Invariant(SourceOffset <= SourceBuffer.QuerySize(), "SourceOffset <= SourceBuffer.QuerySize()");
    ktl::Invariant(SourceBuffer.QuerySize() - SourceOffset >= Length,
        "SourceBuffer.QuerySize() - SourceOffset >= Length");
    if (Length) 
    {
        KMemCpySafe(_Content.get() + TargetOffset, Length, (std::byte*) SourceBuffer.GetBuffer() + SourceOffset, Length);
    }
}

ktl::StatusCode
KBufferStandard::CloneFrom(
    /* [in] */ KBuffer const & SourceBuffer,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    std::uint32_t length = SourceBuffer.QuerySize();
    ktl::StatusCode status = SetSize(length, false, AllocationTag);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    CopyFrom(0, SourceBuffer, 0, length);
    return ktl::status::success;
}


void
KBufferStandard::Move(
    /* [in] */ std::uint32_t TargetOffset,
    /* [in] */ std::uint32_t SourceOffset,
    /* [in] */ std::uint32_t Length
    )
{
    ktl::Invariant(SourceOffset <= _Size, "SourceOffset <= _Size");
    ktl::Invariant(_Size - SourceOffset >= Length, "_Size - SourceOffset >= Length");
    ktl::Invariant(TargetOffset <= _Size, "TargetOffset <= _Size");
    ktl::Invariant(_Size - TargetOffset >= Length, "_Size - TargetOffset >= Length");
    if (Length) {
        std::memmove(_Content.get() + TargetOffset, _Content.get() + SourceOffset, Length);
    }
}

ktl::StatusCode
KBufferStandard::Initialize(
    /* [in] */ std::uint32_t Size,
    /* [in] */ bool PreserveOldContents,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine initializes this KBuffer.

Arguments:

    Size                - Supplies the needed size of the KBuffer.

    PreserveOldContents - Supplies whether or not the old content needs to be preserved after the resize.

    AllocationTag       - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    if (Size <= _MaxSize) {
        _Size = Size;
        return ktl::status::success;
    }

    KUniquePtr<std::byte> newContent(new (AllocationTag, GetThisAllocator()) std::byte[Size]);
    if (!newContent) { return ktl::status::insufficient_resources; }
    auto retained = PreserveOldContents ? _Size : 0;
    if (retained) { std::copy_n(_Content.get(), retained, newContent.get()); }
    std::fill_n(newContent.get() + retained, Size - retained, std::byte{});
    _Size = _MaxSize = Size;
    _Content = std::move(newContent);

    return ktl::status::success;
}

bool
KBufferStandard::operator==(
    /* [in] */ KBuffer const & Right
    )
{
    if (QuerySize() != Right.QuerySize())
    {
        return false;
    }

    return QuerySize() == 0 || std::memcmp(GetBuffer(), Right.GetBuffer(), QuerySize()) == 0;
}

bool
KBufferStandard::operator!=(
    /* [in] */ KBuffer const & Right
    )
{
    return !(*this == Right);
}
