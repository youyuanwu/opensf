// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class ServiceHealthStateChunkList
        : public HealthStateChunkList
    {
        DENY_COPY(ServiceHealthStateChunkList)

    public:
        ServiceHealthStateChunkList();

        ServiceHealthStateChunkList(
            std::uint32_t totalCount,
            std::vector<ServiceHealthStateChunk> && items);

        ServiceHealthStateChunkList(ServiceHealthStateChunkList && other) = default;
        ServiceHealthStateChunkList & operator = (ServiceHealthStateChunkList && other) = default;

        virtual ~ServiceHealthStateChunkList();

        __declspec(property(get = get_Items)) std::vector<ServiceHealthStateChunk> const & Items;
        std::vector<ServiceHealthStateChunk> const & get_Items() const { return items_; }

        __declspec(property(get = get_Count)) size_t Count;
        size_t get_Count() const { return items_.size(); }

        void Add(ServiceHealthStateChunk && item) { items_.push_back(std::move(item)); }

        Common::ErrorCode FromPublicApi(FABRIC_SERVICE_HEALTH_STATE_CHUNK_LIST const * publicServiceHealthStateChunkList);

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_SERVICE_HEALTH_STATE_CHUNK_LIST & publicServiceHealthStateChunkList) const;

        FABRIC_FIELDS_01(items_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(items_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        std::vector<ServiceHealthStateChunk> items_;

    public:
        static constexpr auto json_fields = std::tuple_cat(
            HealthStateChunkList::json_fields,
            std::tuple{
                "Items", &ServiceHealthStateChunkList::items_});
    };
}

