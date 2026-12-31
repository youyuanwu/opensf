// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Naming
{
    class MockServiceTableEntryCache : public Reliability::IServiceTableEntryCache
    {
    public:
        MockServiceTableEntryCache();
        explicit MockServiceTableEntryCache(std::uint64_t generation);

        Common::VersionRangeCollection const & GetVersions() const 
        { 
            return *versions_; 
        }

        size_t GetEmptyPartitionsCount() const
        {
            return cacheIndex_->GetEmptyPartitionsCount();
        }

        size_t GetAllPartitionsCount() const
        {
            return cacheIndex_->GetAllPartitionsCount();
        }

    public:

        //
        // IServiceTableEntryCache
        //
        virtual void SetUpdateHandler(UpdateHandler const & handler);

        virtual void ClearUpdateHandler();

        virtual Common::RwLock & GetCacheLock();

        virtual Reliability::MatchedServiceTableEntryMap GetUpdatesCallerHoldsCacheLock(
            Common::ActivityId const & activityId,
            Reliability::IClientRegistration const &,
            std::vector<Reliability::ServiceNotificationFilterSPtr> const & filters,
            Reliability::GenerationNumber const & clientGeneration,
            Common::VersionRangeCollectionSPtr const & clientVersions,
            /* [out] */ Reliability::GenerationNumber & cacheGeneration,
            /* [out] */ Common::VersionRangeCollectionSPtr & cacheVersions,
            /* [out] */ std::int64_t & lastDeletedEmptyPartitionVersion);

        virtual void GetUpdateMetadata(
            /* [out] */ Reliability::GenerationNumber & cacheGeneration,
            /* [out] */ std::int64_t & lastDeletedEmptyPartitionVersion);

        virtual void GetDeletedVersions(
            Reliability::GenerationNumber const & clientGeneration,
            std::vector<Reliability::VersionedConsistencyUnitId> const & partitionsTocheck,
            /* [out] */ Reliability::GenerationNumber & cacheGeneration,
            /* [out] */ std::vector<std::int64_t> & deletedVersions);

        virtual void GetCurrentVersions(
            /* [out] */ Reliability::GenerationNumber & cacheGeneration,
            /* [out] */ Common::VersionRangeCollectionSPtr & cacheVersions);

    public:

        //
        // Test functions
        //

        void UpdateCacheEntries(std::vector<Reliability::ServiceTableEntrySPtr> const & partitions);

    private:

        UpdateHandler GetHandler();

        UpdateHandler handler_;
        Common::RwLock handlerLock_;
        Reliability::GenerationNumber generation_;
        Common::VersionRangeCollectionSPtr versions_;
        std::unique_ptr<Reliability::NotificationCacheIndex> cacheIndex_;
        Common::RwLock cacheLock_;
    };
}
