// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace HealthManager
    {
        class ProcessInnerQueryRequestAsyncOperation
            : public Common::TimedAsyncOperation
            , public IQueryProcessor
            , public Store::ReplicaActivityTraceComponent<Common::TraceTaskCodes::HealthManager>
        {
            DENY_COPY(ProcessInnerQueryRequestAsyncOperation)
        public:
            ProcessInnerQueryRequestAsyncOperation(
                /* [in] */ EntityCacheManager & entityManager,
                Store::PartitionedReplicaId const & partitionedReplicaId,
                Common::ActivityId const & activityId,
                Common::ErrorCode const & passedThroughError,
                Query::QueryNames::Enum queryName,
                ServiceModel::QueryArgumentMap const & queryArgs,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent);

            virtual ~ProcessInnerQueryRequestAsyncOperation();

            static Common::ErrorCode End(
                Common::AsyncOperationSPtr const & asyncOperation,
                /* [out] */ Transport::MessageUPtr & reply);

            void StartProcessQuery(Common::AsyncOperationSPtr const & thisSPtr);

        protected:
            virtual void OnStart(Common::AsyncOperationSPtr const & thisSPtr) override;

        private:
            Common::ErrorCode GetNodeIdFromQueryArguments(/* [out] */ NodeHealthId & nodeId);
            Common::ErrorCode GetStringQueryArgument(
                std::wstring const & queryParameterName,
                bool acceptEmpty,
                /* [in][out] */ std::wstring & queryParameterValue);

            Common::ErrorCode GetStringQueryArgument(
                std::wstring const & queryParameterName,
                bool acceptEmpty,
                bool isOptionalArg,
                /* [in][out] */ std::wstring & queryParameterValue);

            //
            // Health state chunk queries
            //
            Common::ErrorCode CreateClusterHealthChunkQueryContext(
                /* [in] */ QueryRequestContext & context);

            //
            // Entity queries
            //
            Common::ErrorCode CreateClusterQueryContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateNodeQueryContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreatePartitionQueryContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateReplicaQueryContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateServiceQueryContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateApplicationQueryContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateDeployedApplicationQueryContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateDeployedServicePackageQueryContext(
                /* [in] */ QueryRequestContext & context);

            //
            // List queries
            //
            Common::ErrorCode CreateNodeQueryListContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreatePartitionQueryListContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateReplicaQueryListContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateServiceQueryListContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateApplicationQueryListContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateApplicationUnhealthyEvaluationContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateDeployedApplicationQueryListContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateDeployedApplicationsOnNodeQueryListContext(
                /* [in] */ QueryRequestContext & context);
            Common::ErrorCode CreateDeployedServicePackageQueryListContext(
                /* [in] */ QueryRequestContext & context);

            Common::ErrorCode passedThroughError_;
            EntityCacheManager & entityManager_;
            Query::QueryNames::Enum queryName_;
            ServiceModel::QueryArgumentMap queryArgs_;
            Transport::MessageUPtr reply_;
            std::int64_t startTime_;
        };
    }
}

