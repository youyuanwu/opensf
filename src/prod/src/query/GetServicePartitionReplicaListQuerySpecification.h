// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Query
{
    class GetServicePartitionReplicaListQuerySpecification
        : public AggregateHealthParallelQuerySpecificationBase<ServiceModel::ServiceReplicaQueryResult, std::int64_t>
    {
        DENY_COPY(GetServicePartitionReplicaListQuerySpecification)
    public:

        explicit GetServicePartitionReplicaListQuerySpecification(bool FMMQuery);
        static std::vector<QuerySpecificationSPtr> CreateSpecifications();
        static std::wstring GetSpecificationId(ServiceModel::QueryArgumentMap const & queryArgs);
    protected:

        virtual bool IsEntityInformationQuery(Query::QuerySpecificationSPtr const & querySpecification);
        Common::ErrorCode AddEntityKeyFromHealthResult(/* [in] */ ServiceModel::QueryResult & queryResult, /* [in][out] */ std::map<std::int64_t, FABRIC_HEALTH_STATE> & healthStateMap);
        virtual std::int64_t GetEntityKeyFromEntityResult(ServiceModel::ServiceReplicaQueryResult const & healthInformation);
    private:

        static bool ShouldSendToFMM(ServiceModel::QueryArgumentMap const & queryArgs);
        static std::wstring GetInternalSpecificationId(bool shouldSendToFMM);

    };
}
