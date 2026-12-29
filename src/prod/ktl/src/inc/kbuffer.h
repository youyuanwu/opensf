/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    kbuffer.h

Abstract:

    This file defines the KBuffer class.

Author:

    Norbert P. Kusters (norbertk) 7-Oct-2010

Environment:

    Kernel mode and User mode

Notes:

--*/

#pragma once

class KBuffer : public KObject<KBuffer>, public KShared<KBuffer> 
{
    K_FORCE_SHARED_WITH_INHERITANCE(KBuffer);

public:
    /*++
            Description:

            This routine creates a KBuffer of the requested size and returns a smart pointer to it.

        Arguments:

            Size            - Supplies the needed size of the KBuffer.

            Buffer          - Returns the newly created KBuffer.

            AllocationTag   - Supplies the allocation tag.

            Allocator       - Supplies, optionally, the allocator.

        Return Value:

            NTSTATUS

    --*/
    static
    ktl::StatusCode
    Create(
        std::uint32_t Size,
        KBuffer::SPtr& Buffer,
        KAllocator& Allocator,
        std::uint32_t AllocationTag = KTL_TAG_BUFFER
        );

    /*++
        Description:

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
    static
    ktl::StatusCode
    Create(
        KUniquePtr<std::uint8_t>& AllocationToUse,
        KBuffer::SPtr& Buffer,
        KAllocator& Allocator,
        std::uint32_t AllocationTag = KTL_TAG_BUFFER
        );

        /*++
            Description:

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
    static
    ktl::StatusCode
    CreateOrCopyFrom(
        KBuffer::SPtr& TargetBuffer,
        KBuffer const & SourceBuffer,
        std::uint32_t SourceOffset,
        std::uint32_t Length,
        KAllocator& Allocator,
        std::uint32_t AllocationTag = KTL_TAG_BUFFER
        );

    /*++
        Description:

            This routine copies the given raw string of bytes to the given target buffer, setting the target buffer size to exactly
            the size of SourceBuffer.  If the target buffer doesn't exist, it is created.

        Arguments:

            TargetBuffer    - Supplies the target buffer.

            SourceBuffer    - Supplies the source buffer.

            Allocator           - Supplies the allocator.

            AllocationTag       - Supplies the allocation tag.

        Return Value:

            STATUS_INSUFFICIENT_RESOURCES

            STATUS_SUCCESS

    --*/
    static
    ktl::StatusCode
    CreateOrCopy(
        KBuffer::SPtr& TargetBuffer,
        KBuffer const * SourceBuffer,
        KAllocator& Allocator,
        std::uint32_t AllocationTag = KTL_TAG_BUFFER
        );

    /*++
        Description:

            This routine copies the given raw string of bytes to the given target buffer, setting the target buffer size to exactly
            the size of SourceBufferSize.  If the target buffer doesn't exist, it is created.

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
    static
    ktl::StatusCode
    CreateOrCopy(
        KBuffer::SPtr& TargetBuffer,
        /* SourceBufferSize bytes */ const void* SourceBuffer,
        std::uint32_t SourceBufferSize,
        KAllocator& Allocator,
        std::uint32_t AllocationTag = KTL_TAG_BUFFER
        );

    virtual ktl::StatusCode
    SetSize(
        std::uint32_t NewSize,
        std::uint8_t PreserveOldContents = false,
        std::uint32_t AllocationTag = KTL_TAG_BUFFER
        ) = 0;

    virtual void const *
    GetBuffer() const = 0;

    virtual void*
    GetBuffer() = 0;

    virtual std::uint32_t
    QuerySize() const = 0;

    virtual void
    Zero() = 0;

    virtual void
    Zero(
        std::uint32_t Offset,
        std::uint32_t Length
        ) = 0;

    virtual void
    CopyFrom(
        std::uint32_t TargetOffset,
        KBuffer const & SourceBuffer,
        std::uint32_t SourceOffset,
        std::uint32_t Length
        ) = 0;

    virtual ktl::StatusCode
    CloneFrom(
        KBuffer const & SourceBuffer,
        std::uint32_t AllocationTag = KTL_TAG_BUFFER
        ) = 0;        

    virtual void
    Move(
        std::uint32_t TargetOffset,
        std::uint32_t SourceOffset,
        std::uint32_t Length
        ) = 0;

    virtual std::uint8_t
    operator==(
        KBuffer const& Right
        ) = 0;
        
    virtual std::uint8_t
    operator!=(
        KBuffer const & Right
        ) = 0;
};
