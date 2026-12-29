/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    krangelock.h

Abstract:

    This file defines a range lock object.

Author:

    Norbert P. Kusters (norbertk) 26-Dec-2010

Environment:

Notes:

Revision History:

--*/

#include <mutex>

class KRangeLock : public KObject<KRangeLock>, public KShared<KRangeLock> {

    K_FORCE_SHARED(KRangeLock);

    FAILABLE
    KRangeLock(
        std::uint32_t AllocationTag
        );

    public:

        class AcquireContext : public KAsyncContextBase {

            K_FORCE_SHARED(AcquireContext);

            public:

                KTableEntry TableEntry;
                KListEntry ListEntry;

            private:

                void
                Initialize(
                    );

                void
                InitializeForAcquire(
                    KRangeLock& RangeLock,
                    const opensf::guid* Id,
                    std::uint64_t Offset,
                    std::uint64_t Length
                    );

                void
                OnStart(
                    );

                void
                OnCancel(
                    );

                void
                OnReuse(
                    );

                static
                std::int32_t
                Compare(
                    AcquireContext& First,
                    AcquireContext& Second
                    );

                void
                AcquireRange(
                    );

                void
                ReleaseRange(
                    );

                friend class KRangeLock;

                KRangeLock* _RangeLock;
                opensf::guid _Id;
                std::uint64_t _Offset;
                std::uint64_t _LengthDesired;
                std::uint64_t _LengthAcquired;
                KNodeList<AcquireContext> _Waiters;
                AcquireContext::SPtr _InWaitList;

        };

        static
        ktl::StatusCode
        Create(
            KRangeLock::SPtr& RangeLock,
            KAllocator& Allocator,
            std::uint32_t AllocationTag = KTL_TAG_RANGE_LOCK
            );

        ktl::StatusCode
        AllocateAcquire(
            AcquireContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_RANGE_LOCK
            );

        static
        ktl::StatusCode
        AllocateAcquireStatic(
            AcquireContext::SPtr& Async,
            KAllocator& Allocator,
            std::uint32_t AllocationTag = KTL_TAG_RANGE_LOCK
            );

        void
        AcquireRange(
            AcquireContext& Async,
            std::uint64_t Offset,
            std::uint64_t Length,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            const opensf::guid* Id = NULL
            );

        void
        ReleaseRange(
            AcquireContext& Async
            );

        std::uint8_t
        AreLocksOutstanding(
            );

    private:

        typedef KNodeTable<AcquireContext> LocksTable;

        ktl::StatusCode
        Initialize(
            std::uint32_t AllocationTag
            );

        std::mutex _SpinLock;
        LocksTable::CompareFunction _Compare;
        LocksTable _LocksTable;
        AcquireContext::SPtr _SearchKey;

};
