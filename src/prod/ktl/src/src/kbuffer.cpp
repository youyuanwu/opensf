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

#include <ktl.h>


class KBufferStandard : public KBuffer 
{
    K_FORCE_SHARED(KBufferStandard);

    friend class KBuffer;

    FAILABLE
    KBufferStandard(
        std::uint32_t Size,
        std::uint32_t AllocationTag
        );

    NOFAIL
    KBufferStandard(KUniquePtr<std::uint8_t>& AllocationToUse);

private:
    NTSTATUS
    SetSize(
        std::uint32_t NewSize,
        std::uint8_t PreserveOldContents = false,
        std::uint32_t AllocationTag = KTL_TAG_BUFFER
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
        std::uint32_t Offset,
        std::uint32_t Length
        ) override;

    void
    CopyFrom(
        std::uint32_t TargetOffset,
        KBuffer const & SourceBuffer,
        std::uint32_t SourceOffset,
        std::uint32_t Length
        ) override;

    NTSTATUS
    CloneFrom(
        KBuffer const & SourceBuffer,
        std::uint32_t AllocationTag = KTL_TAG_BUFFER
        ) override;        

    void
    Move(
        std::uint32_t TargetOffset,
        std::uint32_t SourceOffset,
        std::uint32_t Length
        ) override;

    std::uint8_t
    operator==(
        KBuffer const & Right
        ) override;
        
    std::uint8_t
    operator!=(
        KBuffer const & Right
        ) override;

private:
    NTSTATUS
    Initialize(
        std::uint32_t Size,
        std::uint8_t PreserveOldContents,
        std::uint32_t AllocationTag
        );

private:
    std::uint32_t _Size = 0;
    std::uint32_t _MaxSize = 0;
    KUniquePtr<std::uint8_t> _Content;
};


KBuffer::~KBuffer()
{
}

KBuffer::KBuffer()
{
}

KBufferStandard::~KBufferStandard() = default;

KBufferStandard::KBufferStandard(
    std::uint32_t Size,
    std::uint32_t AllocationTag
    )
{
    SetConstructorStatus(Initialize(Size, false, AllocationTag));
}

KBufferStandard::KBufferStandard(KUniquePtr<std::uint8_t>& AllocationToUse)
    : _Content(std::move(AllocationToUse))
{
    if (_Content)
    {
        KFatal(&GetThisKtlSystem() == &KAllocatorSupport::GetAllocator(_Content.get()).GetKtlSystem());
        size_t allocatedSize = KAllocatorSupport::GetAllocatedSize(_Content.get());

        KFatal(allocatedSize <= UINT32_MAX);
        _MaxSize = (std::uint32_t)allocatedSize;
        _Size = _MaxSize;
    }
}

NTSTATUS
KBuffer::Create(
    KUniquePtr<std::uint8_t>& AllocationToUse,
    KBuffer::SPtr& Buffer,
    KAllocator& Allocator,
    std::uint32_t AllocationTag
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
    Buffer = _new(AllocationTag, Allocator) KBufferStandard(AllocationToUse);
    if (!Buffer) 
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return STATUS_SUCCESS;
}



NTSTATUS
KBuffer::Create(
    std::uint32_t Size,
    KBuffer::SPtr& Buffer,
    KAllocator& Allocator,
    std::uint32_t AllocationTag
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
    NTSTATUS status;

    buffer = _new(AllocationTag, Allocator) KBufferStandard(Size, AllocationTag);

    if (!buffer) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = buffer->Status();

    if (!NT_SUCCESS(status)) {
        _delete(buffer);
        return status;
    }

    Buffer = buffer;

    return STATUS_SUCCESS;
}

NTSTATUS
KBuffer::CreateOrCopyFrom(
    KBuffer::SPtr& TargetBuffer,
    KBuffer const & SourceBuffer,
    std::uint32_t SourceOffset,
    std::uint32_t Length,
    KAllocator& Allocator,
    std::uint32_t AllocationTag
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
    NTSTATUS status = STATUS_SUCCESS;

    if (!TargetBuffer) {
        status = KBuffer::Create(Length, TargetBuffer, Allocator, AllocationTag);
    } else {
        status = TargetBuffer->SetSize(Length, false, AllocationTag);
    }

    if (!NT_SUCCESS(status)) {
        return status;
    }

    KAssert(TargetBuffer);
    TargetBuffer->CopyFrom(0, SourceBuffer, SourceOffset, Length);

    return status;
}

NTSTATUS
KBuffer::CreateOrCopy(
    KBuffer::SPtr& TargetBuffer,
    KBuffer const * SourceBuffer,
    KAllocator& Allocator,
    std::uint32_t AllocationTag
    )
{
    NTSTATUS status = STATUS_SUCCESS;

    if (SourceBuffer) {
        status = CreateOrCopy(TargetBuffer, SourceBuffer->GetBuffer(), SourceBuffer->QuerySize(), Allocator, AllocationTag);
    } else if (TargetBuffer) {
        status = TargetBuffer->SetSize(0);
    }

    return status;
}

NTSTATUS
KBuffer::CreateOrCopy(
    KBuffer::SPtr& TargetBuffer,
    /* SourceBufferSize bytes */ const void* SourceBuffer,
    std::uint32_t SourceBufferSize,
    KAllocator& Allocator,
    std::uint32_t AllocationTag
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
    NTSTATUS status;

    if (TargetBuffer) {
        status = TargetBuffer->SetSize(SourceBufferSize, false, AllocationTag);
    } else {
        if (SourceBufferSize) {
            status = KBuffer::Create(SourceBufferSize, TargetBuffer, Allocator, AllocationTag);
        } else {
            status = STATUS_SUCCESS;
        }
    }

    if (!NT_SUCCESS(status)) {
        return status;
    }

    if (SourceBufferSize) {
        KMemCpySafe(TargetBuffer->GetBuffer(), SourceBufferSize, SourceBuffer, SourceBufferSize);
    }

    return STATUS_SUCCESS;
}

NTSTATUS
KBufferStandard::SetSize(
    std::uint32_t NewSize,
    std::uint8_t PreserveOldContents,
    std::uint32_t AllocationTag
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
    std::uint32_t Offset,
    std::uint32_t Length
    )
{
    KFatal(Offset <= _Size);
    KFatal(_Size - Offset >= Length);
    if (Length) {
        std::memset(_Content.get() + Offset, 0, Length);
    }
}

void
KBufferStandard::CopyFrom(
    std::uint32_t TargetOffset,
    KBuffer const & SourceBuffer,
    std::uint32_t SourceOffset,
    std::uint32_t Length
    )
{
    KInvariant(TargetOffset <= _Size);
    KInvariant(_Size - TargetOffset >= Length);
    KInvariant(SourceOffset <= SourceBuffer.QuerySize());
    KInvariant(SourceBuffer.QuerySize() - SourceOffset >= Length);
    if (Length) 
    {
        KMemCpySafe(_Content.get() + TargetOffset, Length, (std::uint8_t*) SourceBuffer.GetBuffer() + SourceOffset, Length);
    }
}

NTSTATUS
KBufferStandard::CloneFrom(
    KBuffer const & SourceBuffer,
    std::uint32_t AllocationTag
    )
{
    std::uint32_t length = SourceBuffer.QuerySize();
    NTSTATUS status = SetSize(length, false, AllocationTag);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    CopyFrom(0, SourceBuffer, 0, length);
    return STATUS_SUCCESS;
}


void
KBufferStandard::Move(
    std::uint32_t TargetOffset,
    std::uint32_t SourceOffset,
    std::uint32_t Length
    )
{
    KFatal(SourceOffset <= _Size);
    KFatal(_Size - SourceOffset >= Length);
    KFatal(TargetOffset <= _Size);
    KFatal(_Size - TargetOffset >= Length);
    if (Length) {
        std::memmove(_Content.get() + TargetOffset, _Content.get() + SourceOffset, Length);
    }
}

NTSTATUS
KBufferStandard::Initialize(
    std::uint32_t Size,
    std::uint8_t PreserveOldContents,
    std::uint32_t AllocationTag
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
        return STATUS_SUCCESS;
    }

    KUniquePtr<std::uint8_t> newContent(_new(AllocationTag, GetThisAllocator()) std::uint8_t[Size]);
    if (!newContent) { return STATUS_INSUFFICIENT_RESOURCES; }
    auto retained = PreserveOldContents ? _Size : 0;
    if (retained) { std::copy_n(_Content.get(), retained, newContent.get()); }
    std::fill_n(newContent.get() + retained, Size - retained, std::uint8_t{});
    _Size = _MaxSize = Size;
    _Content = std::move(newContent);

    return STATUS_SUCCESS;
}

std::uint8_t
KBufferStandard::operator==(
    KBuffer const & Right
    )
{
    if (QuerySize() != Right.QuerySize())
    {
        return false;
    }

    return QuerySize() == 0 || std::memcmp(GetBuffer(), Right.GetBuffer(), QuerySize()) == 0;
}

std::uint8_t
KBufferStandard::operator!=(
    KBuffer const & Right
    )
{
    return !(*this == Right);
}
