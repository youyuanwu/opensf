// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    class ServiceResolverCache 
        : public IServiceTableEntryCache
        , public ServiceLookupTable
        , public Common::TextTraceComponent<Common::TraceTaskCodes::Reliability>
    {
        DENY_COPY(ServiceResolverCache);
    public:
        explicit ServiceResolverCache(Common::ComponentRoot const & root);

        virtual ~ServiceResolverCache();

        __declspec(property(get=get_GenerationNumber)) GenerationNumber Generation;
        GenerationNumber get_GenerationNumber() const;

        __declspec(property(get=get_ServiceLookupTableLock)) Common::RwLock& ServiceLookupTableLock;
        Common::RwLock& get_ServiceLookupTableLock() const { return this->LockObject; }

        bool StoreUpdate_CallerHoldsLock(
            std::vector<ServiceTableEntry> const & newEntries, 
            GenerationNumber const & generationNumber, 
            Common::VersionRangeCollection const & coveredRanges, 
            std::int64_t endVersion,
            /* [in][out] */ ServiceCuidMap & updatedCuids,
            /* [in][out] */ ServiceCuidMap & removedCuids);

        bool TryGetEntryWithCacheMode(VersionedCuid const & partition, CacheMode::Enum refreshMode, /* [out] */ ServiceTableEntry & cachedEntry) const;

        bool IsUpdateNeeded_CallerHoldsLock(ServiceTableEntry const & entry, GenerationNumber const & generationNumber) const;

        Common::VersionRangeCollection GetKnownVersions();

    public:

        //
        // IServiceTableEntryCache
        //
        
        virtual void SetUpdateHandler(IServiceTableEntryCache::UpdateHandler const &);

        virtual void ClearUpdateHandler();

        virtual Common::RwLock & GetCacheLock();

        virtual MatchedServiceTableEntryMap GetUpdatesCallerHoldsCacheLock(
            Common::ActivityId const &,
            IClientRegistration const &,
            std::vector<ServiceNotificationFilterSPtr> const &,
            GenerationNumber const &,
            Common::VersionRangeCollectionSPtr const &,
            /* [out] */ GenerationNumber &,
            /* [out] */ Common::VersionRangeCollectionSPtr &,
            /* [out] */ std::int64_t &);

        virtual void GetUpdateMetadata(
            /* [out] */ GenerationNumber &,
            /* [out] */ std::int64_t &);

        virtual void GetDeletedVersions(
            GenerationNumber const &,
            std::vector<VersionedConsistencyUnitId> const &,
            /* [out] */ GenerationNumber &,
            /* [out] */ std::vector<std::int64_t> &);

        virtual void GetCurrentVersions(
            /* [out] */ GenerationNumber &,
            /* [out] */ Common::VersionRangeCollectionSPtr &);

    private:
        GenerationNumber generationNumber_;
        Common::VersionRangeCollection knownVersions_;

        std::unique_ptr<NotificationCacheIndex> cacheIndex_;
        IServiceTableEntryCache::UpdateHandler handler_;
        Common::ActivityId nextNotificationId_;
    };
}
