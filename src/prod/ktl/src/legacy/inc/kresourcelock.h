/*++

Copyright (c) 2011  Microsoft Corporation

Module Name:

    kresourcelock.h

Abstract:

    This file defines a resource lock class.

Author:

    Norbert P. Kusters (norbertk) 18-Nov-2011

Environment:

    Kernel mode and User mode

Notes:

--*/

#pragma once
#include <mutex>

class KResourceLock : public KObject<KResourceLock>, public KShared<KResourceLock> {

    K_FORCE_SHARED(KResourceLock);

    public:

        class AcquireContext : public KAsyncContextBase {

            K_FORCE_SHARED(AcquireContext);

            public:

            private:

                void
                InitializeForAcquire(
                    /* [in][out] */ KResourceLock& ResourceLock,
                    /* [in] */ bool IsExclusiveAcquire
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

                bool
                DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );

                friend class KResourceLock;

                KListEntry ListEntry;

                KResourceLock::SPtr _ResourceLock;
                bool _IsExclusiveAcquire;

        };

        static
        ktl::StatusCode
        Create(
            /* [out] */ KResourceLock::SPtr& ResourceLock,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_RESOURCE_LOCK
            );

        ktl::StatusCode
        AllocateAcquire(
            /* [out] */ AcquireContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_RESOURCE_LOCK
            );

        void
        AcquireShared(
            /* [in] */ AcquireContext& Async,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL
            );

        bool
        TryAcquireShared(
            );

        void
        AcquireExclusive(
            /* [in] */ AcquireContext& Async,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL
            );

        void
        ReleaseShared(
            );

        void
        ReleaseExclusive(
            );

    private:

        std::mutex _SpinLock;
        std::atomic<std::int32_t> _SharedRefCount;
        std::atomic<bool> _ExclusiveAcquireInProgress;
        AcquireContext* _ExclusiveWaiter;
        KNodeList<AcquireContext> _Waiters;

};
