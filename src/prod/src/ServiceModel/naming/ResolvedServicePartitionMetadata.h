// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Naming
{
    class ResolvedServicePartitionMetadata
    {
    public:
        ResolvedServicePartitionMetadata() {}

        ResolvedServicePartitionMetadata(          
            Common::Guid const &partitionId,
            std::int64_t fmVersion,
            std::int64_t storeVersion,
            Reliability::GenerationNumber const &generationNumber)
            : partitionId_(partitionId)
            , fmVersion_(fmVersion)
            , storeVersion_(storeVersion)
            , generationNumber_(generationNumber)
        {
        }

        __declspec(property(get=get_Cuid)) Common::Guid const & PartitionId;
        inline Common::Guid const & get_Cuid() const { return partitionId_; }

        __declspec(property(get=get_FMVersion)) std::int64_t FMVersion;
        inline std::int64_t get_FMVersion() const { return fmVersion_; }

        __declspec(property(get=get_Generation)) Reliability::GenerationNumber const & Generation;
        inline Reliability::GenerationNumber const & get_Generation() const { return generationNumber_; }

        __declspec(property(get=get_StoreVersion)) std::int64_t StoreVersion;
        inline std::int64_t get_StoreVersion() const { return storeVersion_; }

    private:

        Common::Guid partitionId_;
        std::int64_t fmVersion_{};
        std::int64_t storeVersion_{};
        Reliability::GenerationNumber generationNumber_;

    public:
        static constexpr auto json_fields = std::tuple{
            "PartitionId", Common::JsonWireMember<&ResolvedServicePartitionMetadata::partitionId_>{},
            "FMVersion", Common::JsonWireMember<&ResolvedServicePartitionMetadata::fmVersion_>{},
            "StoreVersion", Common::JsonWireMember<&ResolvedServicePartitionMetadata::storeVersion_>{},
            "GenerationNumber", &ResolvedServicePartitionMetadata::generationNumber_};
    };

    typedef std::shared_ptr<ResolvedServicePartitionMetadata> ResolvedServicePartitionMetadataSPtr;
}
