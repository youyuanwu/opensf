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
            class DeployedServiceReplicaUtility
            {

            public:
                DeployedServiceReplicaUtility();

                Common::ErrorCode GetReplicaQueryResult(
                    Infrastructure::EntityEntryBaseSPtr const & entityEntry,
                    std::wstring const & applicationName,
                    std::wstring const & serviceManifestName,
                    /* [out] */ ServiceModel::DeployedServiceReplicaQueryResult & replicaQueryResult);

                Common::ErrorCode GetReplicaQueryResult(
                    Infrastructure::EntityEntryBaseSPtr const & entityEntry,
                    std::wstring const & serviceManifestName,
                    std::int64_t const & replicaId,
                    /* [out] */ std::wstring & runtimeId,
                    /* [out] */ FailoverUnitDescription & failoverUnitDescription,
                    /* [out] */ ReplicaDescription & replicaDescription,
                    /* [out] */ std::wstring & hostId,
                    /* [out] */ ServiceModel::DeployedServiceReplicaQueryResult & replicaQueryResult);

                Common::AsyncOperationSPtr BeginGetReplicaDetailQuery(
                    ReconfigurationAgent & ra,
                    std::wstring const activityId,
                    Infrastructure::EntityEntryBaseSPtr const & entityEntry,
                    std::wstring const & runtimeId,
                    FailoverUnitDescription const & failoverUnitDescription,
                    ReplicaDescription const & replicaDescription,
                    std::wstring const & hostId,
                    Common::AsyncCallback const & callback,
                    Common::AsyncOperationSPtr const & parent);

                Common::ErrorCode EndGetReplicaDetailQuery(
                    Common::AsyncOperationSPtr const & asyncOperation,
                    /* [out] */ ServiceModel::DeployedServiceReplicaDetailQueryResult & replicaDetailQueryResult);

            private:
                Common::ErrorCode GetDeployedServiceReplicaQueryResult(
                    Infrastructure::ReadOnlyLockedFailoverUnitPtr & entityEntry,
                    std::wstring const & applicationName,
                    std::wstring const & serviceManifestName,
                    /* [out] */ ServiceModel::DeployedServiceReplicaQueryResult & replicaQueryResult);
            };
        }
    }
}
