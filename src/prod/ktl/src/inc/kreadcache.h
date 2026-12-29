/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    kreadcache.h

Abstract:

    This file defines and implements the read cache for the RVD stream store.

Author:

    Norbert P. Kusters (norbertk) 9-Dec-2010

Environment:

Notes:

Revision History:

--*/

#include <mutex>
#include <chrono>

class KReadCache : public KObject<KReadCache>, public KShared<KReadCache> {

    K_FORCE_SHARED(KReadCache);

    NOFAIL
    KReadCache(
        std::uint64_t TotalCacheSize,
        std::uint64_t TargetBurstCacheSize,
        std::uint32_t CorrelatedReferenceTimeoutInSeconds,
        std::uint32_t AllocationTag
        );

    class CacheItem;

    public:

        static const std::uint32_t DefaultCorrelatedReferenceTimeoutInSeconds = 0;

        class RegisterForEvictionContext : public KAsyncContextBase {

            K_FORCE_SHARED(RegisterForEvictionContext);

            public:

                KListEntry RegisterForEvictionListEntry;

            private:

                void
                Initialize(
                    );

                void
                InitializeForRegister(
                    KReadCache& ReadCache,
                    const opensf::guid& FileId,
                    std::uint64_t FileOffset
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

                friend class KReadCache;
                friend class CacheItem;

                KReadCache* _ReadCache;
                opensf::guid _FileId;
                std::uint64_t _FileOffset;
                CacheItem* _Item;

        };

        static
        ktl::StatusCode
        Create(
            std::uint64_t TotalCacheSize,
            std::uint64_t TargetBurstCacheSize,
            KReadCache::SPtr& ReadCache,
            std::uint32_t CorrelatedReferenceTimeoutInSeconds,
            KAllocator& Allocator,
            std::uint32_t AllocationTag = KTL_TAG_READ_CACHE
            );

        void
        SetCacheSize(
            std::uint64_t TotalCacheSize,
            std::uint64_t TargetBurstCacheSize
            );

        void
        QueryCacheSize(
            std::uint64_t& TotalCacheSize,
            std::uint64_t& TargetBurstCacheSize
            );

        void
        QueryCacheUsage(
            std::uint64_t& TotalCacheUsage,
            std::uint64_t& BurstCacheUsage
            );

        ktl::StatusCode
        Add(
            const opensf::guid& FileId,
            std::uint64_t FileOffset,
            KIoBufferElement& IoBufferElement
            );

        std::uint8_t
        Query(
            const opensf::guid& FileId,
            std::uint64_t FileOffset,
            std::uint64_t& ActualFileOffset,
            KIoBufferElement::SPtr& IoBufferElement
            );

        std::uint8_t
        QueryEqualOrNext(
            const opensf::guid& FileId,
            std::uint64_t FileOffset,
            std::uint64_t& CacheItemFileOffset
            );

        void
        RemoveRange(
            const opensf::guid& FileId,
            std::uint64_t FileOffset,
            std::uint64_t Length
            );

        ktl::StatusCode
        AllocateRegisterForEviction(
            RegisterForEvictionContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_READ_CACHE
            );

        void
        RegisterForEviction(
            RegisterForEvictionContext& Async,
            const opensf::guid& FileId,
            std::uint64_t FileOffset,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL
            );

        void
        Touch(
            RegisterForEvictionContext& Async
            );

    private:

        static const int LruKValue = 3;

        class CacheItem {

            K_DENY_COPY(CacheItem);

            public:

                ~CacheItem(
                    );

                NOFAIL
                CacheItem(
                    KReadCache& ReadCache,
                    const opensf::guid& FileId,
                    std::uint64_t FileOffset,
                    KIoBufferElement& IoBufferElement
                    );

                NOFAIL
                CacheItem(
                    const opensf::guid& FileId,
                    std::uint64_t FileOffset,
                    std::uint64_t Length
                    );

                void
                UpdateHistory(
                    std::uint8_t BypassCorrelatedReferenceCheck = false
                    );

                void
                Insert(
                    );

                void
                Remove(
                    );

                void
                Touch(
                    );

                static
                std::int32_t
                RangeCompare(
                    CacheItem& First,
                    CacheItem& Second
                    );

                static
                std::int32_t
                LruKCompare(
                    CacheItem& First,
                    CacheItem& Second
                    );

                KTableEntry RangeTableEntry;
                KListEntry LruListEntry;
                KTableEntry LruKTableEntry;

            private:

                void
                Initialize(
                    KReadCache& ReadCache,
                    const opensf::guid& FileId,
                    std::uint64_t FileOffset,
                    KIoBufferElement& IoBufferElement
                    );

                void
                Initialize(
                    const opensf::guid& FileId,
                    std::uint64_t FileOffset,
                    std::uint64_t Length
                    );

                friend KReadCache;

                KReadCache* _ReadCache;
                opensf::guid _FileId;
                std::uint64_t _FileOffset;
                std::uint64_t _Length;
                KIoBufferElement::SPtr _IoBufferElement;
                std::chrono::steady_clock::time_point _LastTouch{};
                std::uint64_t _TouchHistory[LruKValue];
                std::uint32_t _NextTouchIndex;
                std::uint8_t _InLru;
                KNodeList<RegisterForEvictionContext> _EvictionNotificationList;

        };

        typedef KNodeList<CacheItem> CacheItemList;

        typedef KNodeTable<CacheItem> CacheItemTable;

        void
        Initialize(
            std::uint64_t TotalCacheSize,
            std::uint64_t TargetBurstCacheSize,
            std::uint32_t CorrelatedReferenceTimeoutInSeconds,
            std::uint32_t AllocationTag
            );

        void
        AdjustCacheUsage(
            CacheItemList& DeleteList
            );

        void
        DeleteCacheItems(
            CacheItemList& DeleteList
            );

        void
        RemoveRangeHelper(
            const opensf::guid& FileId,
            std::uint64_t FileOffset,
            std::uint64_t Length,
            CacheItemList& DeleteList
            );

        std::mutex _SpinLock;

        std::uint64_t _TotalCacheSize;
        std::uint64_t _TargetBurstCacheSize;
        std::chrono::seconds _CorrelatedReferenceTimeout;
        std::uint32_t _AllocationTag;

        std::uint64_t _CurrentCacheSize;
        std::uint64_t _CurrentBurstCacheSize;
        std::uint64_t _CurrentSequenceNumber;

        CacheItemTable::CompareFunction _RangeCompare;
        CacheItemTable::CompareFunction _LruKCompare;

        CacheItemTable _RangeSorted;
        CacheItemList _LruList;
        CacheItemTable _LruKSorted;

};
