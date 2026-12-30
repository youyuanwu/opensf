/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    kbitmap.h

Abstract:

    This file defines a kbitmap class.  This class does not own its own allocation.  This is just a lightweight wrapper
    over simple bitmap functionality, leveraging the RTL_BITMAP package.  For a smart pointer based buffer allocator to use
    in conjunction with this, if desired, see KBuffer.

Author:

    Norbert P. Kusters (norbertk) 7-Oct-2010

Environment:

    Kernel mode and User mode

Notes:

--*/

class KBitmap : public KObject<KBitmap> {

    public:

        static
        std::uint32_t
        QueryRequiredBufferSize(
            /* [in] */ std::uint32_t NumberOfBits
            );

        ~KBitmap(
            );

        NOFAIL
        KBitmap(
            );

        FAILABLE
        KBitmap(
            /* [in][out][byte_count(BitmapBufferSize)] */ void* BitmapBuffer,
            /* [in] */ std::uint32_t BitmapBufferSize,
            /* [in] */ std::uint32_t NumberOfBits
            );

        ktl::StatusCode
        Reuse(
            /* [in][out][byte_count(BitmapBufferSize)] */ void* BitmapBuffer,
            /* [in] */ std::uint32_t BitmapBufferSize,
            /* [in] */ std::uint32_t NumberOfBits
            );

        void*
        GetBuffer(
            );

        std::uint32_t
        QueryBufferSize(
            );

        std::uint32_t
        QueryNumberOfBits(
            );

        void
        ClearBits(
            /* [in] */ std::uint32_t StartingBit,
            /* [in] */ std::uint32_t NumberOfBits
            );

        void
        SetBits(
            /* [in] */ std::uint32_t StartingBit,
            /* [in] */ std::uint32_t NumberOfBits
            );

        bool
        CheckBit(
            /* [in] */ std::uint32_t BitNumber
            );

        void
        ClearAllBits(
            );

        void
        SetAllBits(
            );

        std::uint32_t
        QueryNumberOfSetBits(
            );

        bool
        AreBitsClear(
            /* [in] */ std::uint32_t StartingBit,
            /* [in] */ std::uint32_t NumberOfBits
            );

        bool
        AreBitsSet(
            /* [in] */ std::uint32_t StartingBit,
            /* [in] */ std::uint32_t NumberOfBits
            );

        std::uint32_t
        QueryRunLength(
            /* [in] */ std::uint32_t StartingBit,
            /* [out] */ bool& BitValue,
            /* [in][optional] */ std::uint32_t MaxRunLength = 0
            );

        std::uint32_t
        QueryPrecedingRunLength(
            /* [in] */ std::uint32_t StartingBit,
            /* [out] */ bool& IsAllocated,
            /* [in][optional] */ std::uint32_t MaxRunLength = 0
            );

    private:

        K_DENY_COPY(KBitmap);

        std::uint8_t* _Buffer;
        std::uint32_t _BufferSize;
        std::uint32_t _Bits;

};

class KAllocationBitmap : public KObject<KAllocationBitmap>, public KShared<KAllocationBitmap> {

    K_FORCE_SHARED(KAllocationBitmap);

    FAILABLE
    KAllocationBitmap(
        /* [in] */ std::uint32_t NumberOfBits,
        /* [in] */ std::uint32_t AllocationTag
        );

    FAILABLE
    KAllocationBitmap(
        /* [in] */ std::uint32_t NumberOfBits,
        /* [in][out] */ KIoBufferElement& IoBufferElement,
        /* [in] */ std::uint32_t AllocationTag
        );

    public:

        static
        ktl::StatusCode
        Create(
            /* [in] */ std::uint32_t NumberOfBits,
            /* [out] */ KAllocationBitmap::SPtr& AllocatorBitmap,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BITMAP
            );

        static
        ktl::StatusCode
        CreateFromIoBufferElement(
            /* [in] */ std::uint32_t NumberOfBits,
            /* [in][out] */ KIoBufferElement& IoBufferElement,
            /* [out] */ KAllocationBitmap::SPtr& AllocatorBitmap,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BITMAP
            );

        std::uint32_t
        QueryNumberOfBits(
            );

        bool
        Allocate(
            /* [in] */ std::uint32_t NumberOfBits,
            /* [out] */ std::uint32_t& StartBit
            );

        void
        Free(
            /* [in] */ std::uint32_t StartBit,
            /* [in] */ std::uint32_t NumberOfBits
            );

        void
        SetAsAllocated(
            /* [in] */ std::uint32_t StartBit,
            /* [in] */ std::uint32_t NumberOfBits
            );

        void
        SetAsFree(
            /* [in] */ std::uint32_t StartBit,
            /* [in] */ std::uint32_t NumberOfBits
            );

        bool
        CheckIfFree(
            /* [in] */ std::uint32_t StartBit,
            /* [in] */ std::uint32_t NumberOfBits
            );

        bool
        CheckIfAllocated(
            /* [in] */ std::uint32_t StartBit,
            /* [in] */ std::uint32_t NumberOfBits
            );

        std::uint32_t
        QueryNumFreeBits(
            );

        std::uint32_t
        QueryRunLength(
            /* [in] */ std::uint32_t StartingBit,
            /* [out] */ bool& IsAllocated,
            /* [in][optional] */ std::uint32_t MaxRunLength = 0
            );

        std::uint32_t
        QueryPrecedingRunLength(
            /* [in] */ std::uint32_t StartingBit,
            /* [out] */ bool& IsAllocated,
            /* [in][optional] */ std::uint32_t MaxRunLength = 0
            );

        bool
        Verify(
            );

    private:

        struct BitmapRun {
            KListEntry ListEntry;
            KTableEntry StartSort;
            KTableEntry LengthSort;
            std::uint32_t Start;
            std::uint32_t Length;
            std::uint32_t LargestGapLength;
        };

        typedef KNodeList<BitmapRun> BitmapRunList;

        typedef KNodeTable<BitmapRun> BitmapRunTable;

        void
        Zero(
            );

        void
        Cleanup(
            );

        ktl::StatusCode
        Initialize(
            /* [in] */ std::uint32_t NumberOfBits,
            /* [in] */ std::uint32_t AllocationTag
            );

        ktl::StatusCode
        Initialize(
            /* [in] */ std::uint32_t NumberOfBits,
            /* [in][out] */ KIoBufferElement& IoBufferElement,
            /* [in] */ std::uint32_t AllocationTag
            );

        ktl::StatusCode
        CreateFreeList(
            );

        void
        SetupRunsList(
            /* [in][optional] */ BitmapRun* ScanStartRun,
            /* [in] */ std::uint32_t ScanStart,
            /* [in] */ std::uint32_t KnownLargestRun
            );

        void
        FreeWorker(
            /* [in] */ std::uint32_t StartBit,
            /* [in] */ std::uint32_t NumberOfBits,
            /* [in] */ bool BitsMayNotBeAllocated
            );

        void
        SetAllocatedAsFree(
            /* [in] */ std::uint32_t StartBit,
            /* [in] */ std::uint32_t NumberOfBits
            );

        std::uint32_t
        LongestRun(
            /* [in] */ std::uint32_t Start,
            /* [in] */ std::uint32_t End,
            /* [in] */ std::uint32_t UpperBoundForLargestRun
            );

        void
        SetFreeAsAllocated(
            /* [in] */ std::uint32_t  StartBit,
            /* [in] */ std::uint32_t  NumberOfBits
            );

        static
        std::int32_t
        StartCompare(
            /* [in] */ BitmapRun& First,
            /* [in] */ BitmapRun& Second
            );

        static
        std::int32_t
        LengthCompare(
            /* [in] */ BitmapRun& First,
            /* [in] */ BitmapRun& Second
            );

        KBuffer::SPtr _Buffer;
        KIoBufferElement::SPtr _IoBufferElement;
        KBitmap _Bitmap;
        std::uint32_t _NumberOfFreeListBitmapRuns;
        std::unique_ptr<BitmapRun[]> _FreeListBitmapRuns;
        BitmapRunList _FreeList;
        BitmapRunTable::CompareFunction _StartCompare;
        BitmapRunTable::CompareFunction _LengthCompare;
        BitmapRunTable _StartSorted;
        BitmapRunTable _LengthSorted;
        std::uint32_t _FreeBits;

};
