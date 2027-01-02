/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    opensf.ktl.buffers

Abstract:

    This file defines the KBuffer class.

Author:

    Norbert P. Kusters (norbertk) 7-Oct-2010

Environment:

    Kernel mode and User mode

Notes:

--*/

export module opensf.ktl.buffers;
import std;
export import opensf.ktl.system;
export import :checksum;
export import :io;

export inline std::uint32_t K_DefaultHashFunction(KMemRef const& memory)
{
    return KChecksum::Crc32(memory._Address, memory._Size);
}

// Common and Store forward-declare KBuffer without importing Full.
export extern "C++" {
class KBuffer : public KObject<KBuffer>, public KShared<KBuffer>
{
    friend class KShared<KBuffer>;
    friend void ::_delete<KBuffer>(KBuffer*);

protected:
    KBuffer();
    KBuffer(KBuffer const&) = delete;
    KBuffer& operator=(KBuffer const&) = delete;
    virtual ~KBuffer();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KBuffer>;
    using CSPtr = KSharedPtr<KBuffer const>;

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
        /* [in] */ std::uint32_t Size,
        /* [out] */ KBuffer::SPtr& Buffer,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BUFFER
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
        /* [in] */ KUniquePtr<std::byte>& AllocationToUse,
        /* [out] */ KBuffer::SPtr& Buffer,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BUFFER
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
        /* [in][out] */ KBuffer::SPtr& TargetBuffer,
        /* [in] */ KBuffer const & SourceBuffer,
        /* [in] */ std::uint32_t SourceOffset,
        /* [in] */ std::uint32_t Length,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BUFFER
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
        /* [in][out] */ KBuffer::SPtr& TargetBuffer,
        /* [in][optional] */ KBuffer const * SourceBuffer,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BUFFER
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
        /* [in][out] */ KBuffer::SPtr& TargetBuffer,
        /* [in][byte_count(SourceBufferSize)] */ const void* SourceBuffer,
        /* [in] */ std::uint32_t SourceBufferSize,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BUFFER
        );

    virtual ktl::StatusCode
    SetSize(
        /* [in] */ std::uint32_t NewSize,
        /* [in] */ bool PreserveOldContents = false,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BUFFER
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
        /* [in] */ std::uint32_t Offset,
        /* [in] */ std::uint32_t Length
        ) = 0;

    virtual void
    CopyFrom(
        /* [in] */ std::uint32_t TargetOffset,
        /* [in] */ KBuffer const & SourceBuffer,
        /* [in] */ std::uint32_t SourceOffset,
        /* [in] */ std::uint32_t Length
        ) = 0;

    virtual ktl::StatusCode
    CloneFrom(
        /* [in] */ KBuffer const & SourceBuffer,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BUFFER
        ) = 0;

    virtual void
    Move(
        /* [in] */ std::uint32_t TargetOffset,
        /* [in] */ std::uint32_t SourceOffset,
        /* [in] */ std::uint32_t Length
        ) = 0;

    virtual bool
    operator==(
        /* [in] */ KBuffer const& Right
        ) = 0;

    virtual bool
    operator!=(
        /* [in] */ KBuffer const & Right
        ) = 0;
};
}
