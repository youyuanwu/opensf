/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    opensf.ktl.buffers:io

Abstract:

    This file defines the KIoBuffer class.

Author:

    Norbert P. Kusters (norbertk) 1-Oct-2010

Environment:

    User mode

Notes:

--*/

export module opensf.ktl.buffers:io;
import std;
import opensf.ktl.core;

export {
class KIoBuffer;
class KIoBufferStandard;
class KIoBufferView;

class KIoBufferElement : public KShared<KIoBufferElement>, public KObject<KIoBufferElement> {

    friend class KShared<KIoBufferElement>;
    friend void ::_delete<KIoBufferElement>(KIoBufferElement*);

    protected:
        KIoBufferElement();
        KIoBufferElement(KIoBufferElement const&) = delete;
        KIoBufferElement& operator=(KIoBufferElement const&) = delete;
        virtual ~KIoBufferElement();

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<KIoBufferElement>;
        using CSPtr = KSharedPtr<KIoBufferElement const>;

        static
        ktl::StatusCode
        CreateNew(
            /* [in] */ std::uint32_t Size,
            /* [out] */ KIoBufferElement::SPtr& IoBufferElement,
            /* [out][byte_count(Size)] */ void*& Buffer,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_IO_BUFFER
            );

        static
        ktl::StatusCode
        CreateReference(
            /* [in][out] */ KIoBufferElement& SourceIoBufferElement,
            /* [in] */ std::uint32_t Offset,
            /* [in] */ std::uint32_t Size,
            /* [out] */ KIoBufferElement::SPtr& IoBufferElement,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_IO_BUFFER
            );

        const void*
        GetBuffer(
            );

        std::uint32_t
        QuerySize(
            ) const;

        bool
        IsReference(
            );

        enum PageAccess : std::uint32_t
        {
            NoAccess = 0x01,
            ReadOnly = 0x02,
            ReadWrite = 0x04,
            Execute = 0x10,
            ExecuteRead = 0x20,
            ExecuteReadWrite = 0x40
        };

        ktl::StatusCode
        SetPageAccess(
            /* [in] */ std::uint32_t ProtectFlag
        );

    protected:

        KIoBufferElement(
            /* [in] */ std::uint32_t Size,
            /* [in] */ std::uint32_t AllocationTag
            );

        KIoBufferElement(
            /* [in][out] */ KIoBufferElement& SourceIoBufferElement,
            /* [in] */ std::uint32_t Offset,
            /* [in] */ std::uint32_t Size
            );

        KIoBufferElement(
            /* [in] */ void* Source,
            /* [in] */ std::uint32_t Size
            );

        virtual
        void*
        PageAlignedAllocate(
            /* [in] */ std::uint32_t Size,
            /* [in] */ std::uint32_t AllocationTag
            );

        virtual
        void
        PageAlignedFree(
            /* [in] */ void* Buffer,
            /* [in] */ std::uint32_t Size
            );

    private:

        static
        ktl::StatusCode
        CreateEmptyReference(
            /* [out] */ KIoBufferElement::SPtr& IoBufferElement,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_IO_BUFFER
            );

        ktl::StatusCode
        InitializeNew(
            /* [in] */ std::uint32_t Size,
            /* [in] */ std::uint32_t AllocationTag
            );

        void
        InitializeReference(
            /* [in][out] */ KIoBufferElement& SourceIoBufferElement,
            /* [in] */ std::uint32_t Offset,
            /* [in] */ std::uint32_t Size,
            /* [in] */ bool IsViewMode
            );

        void
        InitializeEmptyReference(
            );

        void
        SetReference(
            /* [in] */ KIoBufferElement& SourceIoBufferElement,
            /* [in] */ std::uint32_t Offset,
            /* [in] */ std::uint32_t Size
            );

        void
        ClearReference(
            );

        friend class KIoBuffer;
        friend class KIoBufferStandard;
        friend class KIoBufferView;

        KIoBufferElement::SPtr _SourceIoBufferElement;
        KIoBufferElement::SPtr _Link;
        bool _InIoBuffer;

    protected:
        void* _Buffer;
        std::uint32_t _Size;
        bool _FreeBuffer;
        bool _IsReference;
        bool _PageAccessChanged = false;
};

class KIoBuffer : public KShared<KIoBuffer>, public KObject<KIoBuffer> {

    friend class KShared<KIoBuffer>;
    friend void ::_delete<KIoBuffer>(KIoBuffer*);

    protected:
        KIoBuffer();
        KIoBuffer(KIoBuffer const&) = delete;
        KIoBuffer& operator=(KIoBuffer const&) = delete;
        virtual ~KIoBuffer();

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<KIoBuffer>;
        using CSPtr = KSharedPtr<KIoBuffer const>;

        static
        ktl::StatusCode
        CreateEmpty(
            /* [out] */ KIoBuffer::SPtr& IoBuffer,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_IO_BUFFER
            );

        static
        ktl::StatusCode
        CreateSimple(
            /* [in] */ std::uint32_t Size,
            /* [out] */ KIoBuffer::SPtr& IoBuffer,
            /* [out][byte_count(Size)] */ void*& Buffer,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_IO_BUFFER
            );

        virtual
        ktl::StatusCode
        CreateAlias(
            /* [out] */ KIoBuffer::SPtr& IoBuffer
            );

        virtual
        void
        AddIoBufferElement(
            /* [in] */ KIoBufferElement& IoBufferElement
            ) = 0;

        virtual
        bool
        RemoveIoBufferElement(
            /* [out] */ KIoBufferElement::SPtr& IoBufferElement
            ) = 0;

        virtual
        std::uint32_t
        QueryNumberOfIoBufferElements(
            ) = 0;

        virtual
        std::uint32_t
        QuerySize(
            ) const = 0;

        virtual
        KIoBufferElement*
        First(
            ) = 0;

        virtual
        KIoBufferElement*
        Next(
            /* [in] */ KIoBufferElement& IoBufferElement
            ) = 0;

        virtual
        void
        Clear(
            ) = 0;

        ktl::StatusCode
        AddIoBufferElementReference(
            /* [in] */ KIoBufferElement& SourceIoBufferElement,
            /* [in] */ std::uint32_t SourceStartingOffset,
            /* [in] */ std::uint32_t Size,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_IO_BUFFER
            );

        ktl::StatusCode
        AddIoBufferReference(
            /* [in][out] */ KIoBuffer& SourceIoBuffer,
            /* [in] */ std::uint32_t SourceStartingOffset,
            /* [in] */ std::uint32_t Size,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_IO_BUFFER
            );

        void
        AddIoBuffer(
            /* [in][out] */ KIoBuffer& IoBuffer
            );

        void* GetContiguousPointer(
            /* [in][out] */ KIoBufferElement::SPtr& ElementHint,
            /* [in][out] */ std::uint32_t& PositionHint,
            /* [in] */ std::uint32_t Offset,
            /* [in] */ std::uint32_t Size
            );
};

class KIoBufferView : public KIoBuffer {

    friend class KShared<KIoBufferView>;
    friend void ::_delete<KIoBufferView>(KIoBufferView*);
    KIoBufferView(KIoBufferView const&) = delete;
    KIoBufferView& operator=(KIoBufferView const&) = delete;
    ~KIoBufferView() override;

    KIoBufferView(
        /* [in] */ std::uint32_t AllocationTag
        );

    public:
        using SPtr = KSharedPtr<KIoBufferView>;
        using CSPtr = KSharedPtr<KIoBufferView const>;

        static
        ktl::StatusCode
        Create(
            /* [out] */ KIoBufferView::SPtr& IoBufferView,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_IO_BUFFER
            );

        void
        SetView(
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ std::uint32_t Offset,
            /* [in] */ std::uint32_t Length
            );

        void
        AddIoBufferElement(
            /* [in] */ KIoBufferElement& IoBufferElement
            ) override;

        bool
        RemoveIoBufferElement(
            /* [out] */ KIoBufferElement::SPtr& IoBufferElement
            ) override;

        std::uint32_t
        QueryNumberOfIoBufferElements(
            ) override;

        std::uint32_t
        QuerySize(
            ) const override;

        KIoBufferElement*
        First(
            ) override;

        KIoBufferElement*
        Next(
            /* [in] */ KIoBufferElement& IoBufferElement
            ) override;

        void
        Clear(
            ) override;

    private:

        ktl::StatusCode
        Initialize(
            /* [in] */ std::uint32_t AllocationTag
            );

        KIoBuffer::SPtr _IoBuffer;
        KIoBufferElement::SPtr _First;
        KIoBufferElement::SPtr _Last;

        std::uint32_t _NumberOfIoBufferElements;
        std::uint32_t _Size;

};


//** Utility class to ease access to KIoBuffer (segmented) contents
//
//  Description:
//      This class implements a stream abstraction over the contents of a KIoBuffer instance.
//      It maintains a current location (in terms of offset) into the contents. There are
//      primitives for advancing the cursor (Skip), positioning it (PostionTo), and fetching
//      the current position (GetPosition).
//
//      The contents can be interated over via the Iterate() method and a caller supplied callback
//      KDelegate (InterationCallback). In addition, there are methods for fetching and storing
//      into and from the stream (Pull and Put). In the cases of Pull and Put, both raw byte and
//      strong type-safe access is supported.
//
//      To support the corner cases where raw access to the underlying buffer contents is desired,
//      GetBufferPointer() and GetBufferPointerRange() may be used.
//
//      There are also Reset() and Reuse() methods.
//
class KIoBufferStream
{
public:
    inline
    KIoBufferStream()
    {
        Reset();
    }

    KIoBufferStream(KIoBuffer& IoBuffer, std::uint32_t InitialOffset = 0,
                    std::uint32_t IoBufferLimit = std::numeric_limits<std::uint32_t>::max());

    //** Disassocate a KIoBufferStream with a KIoBuffer
    inline
    void
    Reset()
    {
        _Buffer.Reset();
        InternalClear();
    }

    //** Associate a KIoBufferStream with a KIoBuffer (and optionally set its cursor - defaulted to 0)
    bool
    Reuse(KIoBuffer& IoBuffer, std::uint32_t InitialOffset = 0,
          std::uint32_t IoBufferLimit = std::numeric_limits<std::uint32_t>::max());

    //** Position the cursor of a KIoBufferStream to a specific offset in the assocated KIoBuffer.
    //
    //   Returns: FALSE  - If the location is out of range for the KIoBuffer OR there is not an assocated
    //                     KIoBuffer.
    //
    bool
    PositionTo(std::uint32_t Offset);

    //** Return the current position of a KIoBufferStream
    inline
    std::uint32_t
    GetPosition() const
    {
        return _Position;
    }

    //** User provided callback delegate to the Iterate() method.
    //
    //   Description:
    //      For each continous fragment of memory interated over for a given Iterate() call,
    //      this caller provided delegate is invoked.
    //
    //  Parameters:
    //      IoBufferFragement   - pointer to the base of the continous memory fragment.
    //      FragmentSize        - size of the current memory fragment.
    //
    //  Returns:
    //      !NT_SUCCESS         - Aborts the current Iterate() and the status is returned to the
    //                            Iterate() caller.
    //
    typedef KDelegate<ktl::StatusCode(
        /* [in] */ void* IoBufferFragment,
        /* [in][out] */ std::uint32_t& FragmentSize
    )> InterationCallback;

    //** Iterate over the underlying KIoBuffer contents from the current position to the
    //   interval provided (InterationSize) invoking a caller provided delegate for each
    //   continous memory fragment within that interval.
    //
    //  Parameters:
    //      Callback        - User callback to invoke for each fragment.
    //      InterationSize  - Limit on the interation interval [currectPos, currectPos + InterationSize -1]
    //
    //  Returns:
    //      STATUS_SUCCESS          - Interval interated over - Current Position += InterationSize.
    //      STATUS_ACCESS_VIOLATION - Range error OR no KIoBuffer assocated with the KIoBufferStream.
    //      <any failure from Callback invocations>
    //
    ktl::StatusCode
    Iterate(InterationCallback Callback, std::uint32_t InterationSize);

    //** Advance the KIoBufferStream cursor by a specifc (LengthToSkip) amount
    //
    //  Returns:    FALSE - Out of range OR no KIoBuffer assocated with the KIoBufferStream.
    //
    bool
    Skip(std::uint32_t LengthToSkip);

    //** Pull an intance of type-T from the stream; copying it to a given location (Result).
    //
    //  Returns:
    //      TRUE    - Result is set with the desired contents and Current Position += sizeof(T)
    //      FALSE   - Out of range OR no KIoBuffer assocated with the KIoBufferStream.
    //
    template<typename T>
    bool
    Pull(/* [out] */ T& Result)
    {
        return Pull(&Result, sizeof(T));
    }

    //** Pull a block of memory of a given size (ResultSize) from the stream; copying it to a given
    //   location (ResultPtr).
    //
    //  Returns:
    //      TRUE    - The desired contents are retrieved from Current Location and stored at *ResultPtr
    //                and Current Position += ResultSize.
    //
    //      FALSE   - Out of range OR no KIoBuffer assocated with the KIoBufferStream.
    //
    bool
    Pull(/* [out] */ void *const ResultPtr, /* [in] */ std::uint32_t ResultSize);

    //** Store an intance of type-T into the stream; copying it from a given location (Src).
    //
    //  Returns:
    //      TRUE    - Src is stored at Current Position and Current Position += sizeof(T)
    //      FALSE   - Out of range OR no KIoBuffer assocated with the KIoBufferStream.
    //
    template<typename T>
    bool
    Put(/* [in] */ T& Src)
    {
        return Put(&Src, sizeof(T));
    }

    //** Store a block of memory of a given size (Size) into the stream; copying it from a given
    //   location (SrcPtr).
    //
    //  Returns:
    //      TRUE    - The desired contents are stored at Current Location and Current Position += Size.
    //
    //      FALSE   - Out of range OR no KIoBuffer assocated with the KIoBufferStream.
    //
    bool
    Put(/* [in] */ void const *const SrcPtr, /* [in] */ std::uint32_t Size);

    //** Get access to the memory in a KIoBufferStream's current position.
    //
    //  Returns:
    //      nullptr - No KIoBuffer assocated with the KIoBufferStream.
    //
    inline
    void*
    GetBufferPointer()
    {
        return _CurrentElementBufferBase + _CurrentElementOffset;
    }

    //** Return the limit (size) of the underlying memory at a KIoBufferStream's current position.
    //
    //  Returns:
    //      0 - No KIoBuffer assocated with the KIoBufferStream.
    //
    inline
    std::uint32_t
    GetBufferPointerRange() const
    {
        return _CurrentElementSize - _CurrentElementOffset;
    }


    //** Utility function to copy a block of a given size (Size) from a KIoBuffer (IoBuffer) at
    //   a specified offset (SrcOffset) to a provided memory location (ResultPtr)
    //
    //  Returns:
    //      FALSE   - Out of range
    //
    static
    bool
    CopyFrom(/* [in] */ KIoBuffer const & IoBuffer, /* [in] */ std::uint32_t SrcOffset, /* [in] */ std::uint32_t Size, /* [out][byte_count(Size)] */ void *const ResultPtr);

    //** Utility function to copy a block of a given size (Size) to a KIoBuffer (IoBuffer) at
    //   a specified offset (DestOffset) to a provided memory location (SrcPtr)
    //
    //  Returns:
    //      FALSE   - Out of range
    //
    static
    bool
    CopyTo(/* [in] */ KIoBuffer& IoBuffer, /* [in] */ std::uint32_t DestOffset, /* [in] */ std::uint32_t Size, /* [in][byte_count(Size)] */ void const *const SrcPtr);

private:
    ktl::StatusCode
    MoveToBufferIterator(void* IoBufferFragment, std::uint32_t& FragmentSize);

    ktl::StatusCode
    MoveFromBufferIterator(void* IoBufferFragment, std::uint32_t& FragmentSize);

    void
    InternalClear();

private:
    KIoBuffer::SPtr         _Buffer;
    KIoBufferElement::SPtr  _CurrentElement;
    std::uint32_t                   _CurrentElementOffset;
    std::uint32_t                   _CurrentElementSize;
    std::byte*                  _CurrentElementBufferBase;
    std::uint32_t                   _Position;
    std::uint32_t                   _MaxPosition;

    std::byte*                  _MoveInteratorState;
};
}

inline void
KIoBufferStream::InternalClear()
{
    _CurrentElement.Reset();
    _CurrentElementBufferBase = nullptr;
    _CurrentElementOffset = 0;
    _CurrentElementSize = 0;
}

inline bool
KIoBufferStream::Reuse(KIoBuffer& IoBuffer, std::uint32_t InitialOffset, std::uint32_t IoBufferLimit)
{
    if (InitialOffset > IoBufferLimit)
    {
        return false;
    }

    if (IoBuffer.QueryNumberOfIoBufferElements() == 1)
    {
        // Optimize for single buffer case
        _Buffer = &IoBuffer;
        _CurrentElement = IoBuffer.First();
        _CurrentElementOffset = InitialOffset;
        auto const limit = IoBufferLimit == std::numeric_limits<std::uint32_t>::max() ? IoBufferLimit : IoBufferLimit + 1;
        _CurrentElementSize = std::min(_CurrentElement->QuerySize(), limit);
        _MaxPosition = _CurrentElementSize - 1;
        _CurrentElementBufferBase = (std::byte*)_CurrentElement->GetBuffer();
        _Position = InitialOffset;
        return (InitialOffset < _CurrentElementSize);
    }

    _Buffer = &IoBuffer;
    InternalClear();
    _MaxPosition = std::min(IoBuffer.QuerySize() - 1, IoBufferLimit);
    return PositionTo(InitialOffset);
}
