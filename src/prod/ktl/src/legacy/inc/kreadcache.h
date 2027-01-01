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
        /* [in] */ std::uint64_t TotalCacheSize,
        /* [in] */ std::uint64_t TargetBurstCacheSize,
        /* [in] */ std::uint32_t CorrelatedReferenceTimeoutInSeconds,
        /* [in] */ std::uint32_t AllocationTag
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
                    /* [in][out] */ KReadCache& ReadCache,
                    /* [in] */ const opensf::guid& FileId,
                    /* [in] */ std::uint64_t FileOffset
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
            /* [in] */ std::uint64_t TotalCacheSize,
            /* [in] */ std::uint64_t TargetBurstCacheSize,
            /* [out] */ KReadCache::SPtr& ReadCache,
            /* [in] */ std::uint32_t CorrelatedReferenceTimeoutInSeconds,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_READ_CACHE
            );

        void
        SetCacheSize(
            /* [in] */ std::uint64_t TotalCacheSize,
            /* [in] */ std::uint64_t TargetBurstCacheSize
            );

        void
        QueryCacheSize(
            /* [out] */ std::uint64_t& TotalCacheSize,
            /* [out] */ std::uint64_t& TargetBurstCacheSize
            );

        void
        QueryCacheUsage(
            /* [out] */ std::uint64_t& TotalCacheUsage,
            /* [out] */ std::uint64_t& BurstCacheUsage
            );

        ktl::StatusCode
        Add(
            /* [in] */ const opensf::guid& FileId,
            /* [in] */ std::uint64_t FileOffset,
            /* [in][out] */ KIoBufferElement& IoBufferElement
            );

        bool
        Query(
            /* [in] */ const opensf::guid& FileId,
            /* [in] */ std::uint64_t FileOffset,
            /* [out] */ std::uint64_t& ActualFileOffset,
            /* [out] */ KIoBufferElement::SPtr& IoBufferElement
            );

        bool
        QueryEqualOrNext(
            /* [in] */ const opensf::guid& FileId,
            /* [in] */ std::uint64_t FileOffset,
            /* [out] */ std::uint64_t& CacheItemFileOffset
            );

        void
        RemoveRange(
            /* [in] */ const opensf::guid& FileId,
            /* [in] */ std::uint64_t FileOffset,
            /* [in] */ std::uint64_t Length
            );

        ktl::StatusCode
        AllocateRegisterForEviction(
            /* [out] */ RegisterForEvictionContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_READ_CACHE
            );

        void
        RegisterForEviction(
            /* [in][out] */ RegisterForEvictionContext& Async,
            /* [in] */ const opensf::guid& FileId,
            /* [in] */ std::uint64_t FileOffset,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL
            );

        void
        Touch(
            /* [in] */ RegisterForEvictionContext& Async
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
                    /* [in] */ KReadCache& ReadCache,
                    /* [in] */ const opensf::guid& FileId,
                    /* [in] */ std::uint64_t FileOffset,
                    /* [in] */ KIoBufferElement& IoBufferElement
                    );

                NOFAIL
                CacheItem(
                    /* [in] */ const opensf::guid& FileId,
                    /* [in] */ std::uint64_t FileOffset,
                    /* [in] */ std::uint64_t Length
                    );

                void
                UpdateHistory(
                    /* [in] */ bool BypassCorrelatedReferenceCheck = false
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
                    /* [in] */ CacheItem& First,
                    /* [in] */ CacheItem& Second
                    );

                static
                std::int32_t
                LruKCompare(
                    /* [in] */ CacheItem& First,
                    /* [in] */ CacheItem& Second
                    );

                KTableEntry RangeTableEntry;
                KListEntry LruListEntry;
                KTableEntry LruKTableEntry;

            private:

                void
                Initialize(
                    /* [in] */ KReadCache& ReadCache,
                    /* [in] */ const opensf::guid& FileId,
                    /* [in] */ std::uint64_t FileOffset,
                    /* [in] */ KIoBufferElement& IoBufferElement
                    );

                void
                Initialize(
                    /* [in] */ const opensf::guid& FileId,
                    /* [in] */ std::uint64_t FileOffset,
                    /* [in] */ std::uint64_t Length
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
                bool _InLru;
                KNodeList<RegisterForEvictionContext> _EvictionNotificationList;

        };

        typedef KNodeList<CacheItem> CacheItemList;

        typedef KNodeTable<CacheItem> CacheItemTable;

        void
        Initialize(
            /* [in] */ std::uint64_t TotalCacheSize,
            /* [in] */ std::uint64_t TargetBurstCacheSize,
            /* [in] */ std::uint32_t CorrelatedReferenceTimeoutInSeconds,
            /* [in] */ std::uint32_t AllocationTag
            );

        void
        AdjustCacheUsage(
            /* [in][out] */ CacheItemList& DeleteList
            );

        void
        DeleteCacheItems(
            /* [in][out] */ CacheItemList& DeleteList
            );

        void
        RemoveRangeHelper(
            /* [in] */ const opensf::guid& FileId,
            /* [in] */ std::uint64_t FileOffset,
            /* [in] */ std::uint64_t Length,
            /* [in][out] */ CacheItemList& DeleteList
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
