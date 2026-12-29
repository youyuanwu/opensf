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
                    KResourceLock& ResourceLock,
                    std::uint8_t IsExclusiveAcquire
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

                std::uint8_t
                DoComplete(
                    ktl::StatusCode Status
                    );

                friend class KResourceLock;

                KListEntry ListEntry;

                KResourceLock::SPtr _ResourceLock;
                std::uint8_t _IsExclusiveAcquire;

        };

        static
        ktl::StatusCode
        Create(
            KResourceLock::SPtr& ResourceLock,
            KAllocator& Allocator,
            std::uint32_t AllocationTag = KTL_TAG_RESOURCE_LOCK
            );

        ktl::StatusCode
        AllocateAcquire(
            AcquireContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_RESOURCE_LOCK
            );

        void
        AcquireShared(
            AcquireContext& Async,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL
            );

        std::uint8_t
        TryAcquireShared(
            );

        void
        AcquireExclusive(
            AcquireContext& Async,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL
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
