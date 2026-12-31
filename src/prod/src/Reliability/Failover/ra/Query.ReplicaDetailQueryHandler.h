// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace Query
        {
            class ReplicaDetailQueryHandler : public IQueryHandler
            {

            public:
                ReplicaDetailQueryHandler(
                    ReconfigurationAgent & ra,
                    QueryUtility queryUtility,
                    DeployedServiceReplicaUtility deployedServiceReplicaUtility);

                ReplicaDetailQueryHandler(const ReplicaDetailQueryHandler & handler);

                void ProcessQuery(
                    Federation::RequestReceiverContextUPtr && context,
                    ServiceModel::QueryArgumentMap const & queryArgs,
                    std::wstring const & activityId) override;

            private:
                static Common::ErrorCode ValidateAndGetParameters(
                    ServiceModel::QueryArgumentMap const & queryArgs,
                    /* [out] */ std::wstring & serviceManifestName,
                    /* [out] */ FailoverUnitId & failoverUnitId,
                    /* [out] */ std::int64_t & replicaId);

                void OnCompleteSendResponse(
                    std::wstring const & activityId,
                    Federation::RequestReceiverContext & context,
                    Common::AsyncOperationSPtr const& operation,
                    ServiceModel::DeployedServiceReplicaQueryResult & replicaQueryResult);

            private:
                ReconfigurationAgent & ra_;
                QueryUtility queryUtility_;
                DeployedServiceReplicaUtility deployedServiceReplicaUtility_;
            };
        }
    }
}
