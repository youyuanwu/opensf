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
        /* [in] */ std::uint32_t AllocationTag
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
                    /* [in][out] */ KRangeLock& RangeLock,
                    /* [in][optional] */ const opensf::guid* Id,
                    /* [in] */ std::uint64_t Offset,
                    /* [in] */ std::uint64_t Length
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
                    /* [in] */ AcquireContext& First,
                    /* [in] */ AcquireContext& Second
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
            /* [out] */ KRangeLock::SPtr& RangeLock,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_RANGE_LOCK
            );

        ktl::StatusCode
        AllocateAcquire(
            /* [out] */ AcquireContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_RANGE_LOCK
            );

        static
        ktl::StatusCode
        AllocateAcquireStatic(
            /* [out] */ AcquireContext::SPtr& Async,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_RANGE_LOCK
            );

        void
        AcquireRange(
            /* [in][out] */ AcquireContext& Async,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ std::uint64_t Length,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ const opensf::guid* Id = NULL
            );

        void
        ReleaseRange(
            /* [in][out] */ AcquireContext& Async
            );

        bool
        AreLocksOutstanding(
            );

    private:

        typedef KNodeTable<AcquireContext> LocksTable;

        ktl::StatusCode
        Initialize(
            /* [in] */ std::uint32_t AllocationTag
            );

        std::mutex _SpinLock;
        LocksTable::CompareFunction _Compare;
        LocksTable _LocksTable;
        AcquireContext::SPtr _SearchKey;

};
