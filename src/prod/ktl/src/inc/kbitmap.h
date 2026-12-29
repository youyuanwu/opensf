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
            std::uint32_t NumberOfBits
            );

        ~KBitmap(
            );

        NOFAIL
        KBitmap(
            );

        FAILABLE
        KBitmap(
            /* BitmapBufferSize bytes */ void* BitmapBuffer,
            std::uint32_t BitmapBufferSize,
            std::uint32_t NumberOfBits
            );

        ktl::StatusCode
        Reuse(
            /* BitmapBufferSize bytes */ void* BitmapBuffer,
            std::uint32_t BitmapBufferSize,
            std::uint32_t NumberOfBits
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
            std::uint32_t StartingBit,
            std::uint32_t NumberOfBits
            );

        void
        SetBits(
            std::uint32_t StartingBit,
            std::uint32_t NumberOfBits
            );

        std::uint8_t
        CheckBit(
            std::uint32_t BitNumber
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

        std::uint8_t
        AreBitsClear(
            std::uint32_t StartingBit,
            std::uint32_t NumberOfBits
            );

        std::uint8_t
        AreBitsSet(
            std::uint32_t StartingBit,
            std::uint32_t NumberOfBits
            );

        std::uint32_t
        QueryRunLength(
            std::uint32_t StartingBit,
            std::uint8_t& BitValue,
            std::uint32_t MaxRunLength = 0
            );

        std::uint32_t
        QueryPrecedingRunLength(
            std::uint32_t StartingBit,
            std::uint8_t& IsAllocated,
            std::uint32_t MaxRunLength = 0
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
        std::uint32_t NumberOfBits,
        std::uint32_t AllocationTag
        );

    FAILABLE
    KAllocationBitmap(
        std::uint32_t NumberOfBits,
        KIoBufferElement& IoBufferElement,
        std::uint32_t AllocationTag
        );

    public:

        static
        ktl::StatusCode
        Create(
            std::uint32_t NumberOfBits,
            KAllocationBitmap::SPtr& AllocatorBitmap,
            KAllocator& Allocator,
            std::uint32_t AllocationTag = KTL_TAG_BITMAP
            );

        static
        ktl::StatusCode
        CreateFromIoBufferElement(
            std::uint32_t NumberOfBits,
            KIoBufferElement& IoBufferElement,
            KAllocationBitmap::SPtr& AllocatorBitmap,
            KAllocator& Allocator,
            std::uint32_t AllocationTag = KTL_TAG_BITMAP
            );

        std::uint32_t
        QueryNumberOfBits(
            );

        std::uint8_t
        Allocate(
            std::uint32_t NumberOfBits,
            std::uint32_t& StartBit
            );

        void
        Free(
            std::uint32_t StartBit,
            std::uint32_t NumberOfBits
            );

        void
        SetAsAllocated(
            std::uint32_t StartBit,
            std::uint32_t NumberOfBits
            );

        void
        SetAsFree(
            std::uint32_t StartBit,
            std::uint32_t NumberOfBits
            );

        std::uint8_t
        CheckIfFree(
            std::uint32_t StartBit,
            std::uint32_t NumberOfBits
            );

        std::uint8_t
        CheckIfAllocated(
            std::uint32_t StartBit,
            std::uint32_t NumberOfBits
            );

        std::uint32_t
        QueryNumFreeBits(
            );

        std::uint32_t
        QueryRunLength(
            std::uint32_t StartingBit,
            std::uint8_t& IsAllocated,
            std::uint32_t MaxRunLength = 0
            );

        std::uint32_t
        QueryPrecedingRunLength(
            std::uint32_t StartingBit,
            std::uint8_t& IsAllocated,
            std::uint32_t MaxRunLength = 0
            );

        std::uint8_t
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
            std::uint32_t NumberOfBits,
            std::uint32_t AllocationTag
            );

        ktl::StatusCode
        Initialize(
            std::uint32_t NumberOfBits,
            KIoBufferElement& IoBufferElement,
            std::uint32_t AllocationTag
            );

        ktl::StatusCode
        CreateFreeList(
            );

        void
        SetupRunsList(
            BitmapRun* ScanStartRun,
            std::uint32_t ScanStart,
            std::uint32_t KnownLargestRun
            );

        void
        FreeWorker(
            std::uint32_t StartBit,
            std::uint32_t NumberOfBits,
            std::uint8_t BitsMayNotBeAllocated
            );

        void
        SetAllocatedAsFree(
            std::uint32_t StartBit,
            std::uint32_t NumberOfBits
            );

        std::uint32_t
        LongestRun(
            std::uint32_t Start,
            std::uint32_t End,
            std::uint32_t UpperBoundForLargestRun
            );

        void
        SetFreeAsAllocated(
            std::uint32_t  StartBit,
            std::uint32_t  NumberOfBits
            );

        static
        std::int32_t
        StartCompare(
            BitmapRun& First,
            BitmapRun& Second
            );

        static
        std::int32_t
        LengthCompare(
            BitmapRun& First,
            BitmapRun& Second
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
