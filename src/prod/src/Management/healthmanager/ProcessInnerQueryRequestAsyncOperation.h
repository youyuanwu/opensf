// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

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
                EntityCacheManager & entityManager,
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
                Transport::MessageUPtr & reply);

            void StartProcessQuery(Common::AsyncOperationSPtr const & thisSPtr);

        protected:
            virtual void OnStart(Common::AsyncOperationSPtr const & thisSPtr) override;

        private:
            Common::ErrorCode GetNodeIdFromQueryArguments(NodeHealthId & nodeId);
            Common::ErrorCode GetStringQueryArgument(
                std::wstring const & queryParameterName,
                bool acceptEmpty,
                std::wstring & queryParameterValue);

            Common::ErrorCode GetStringQueryArgument(
                std::wstring const & queryParameterName,
                bool acceptEmpty,
                bool isOptionalArg,
                std::wstring & queryParameterValue);

            //
            // Health state chunk queries
            //
            Common::ErrorCode CreateClusterHealthChunkQueryContext(
                QueryRequestContext & context);

            //
            // Entity queries
            //
            Common::ErrorCode CreateClusterQueryContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateNodeQueryContext(
                QueryRequestContext & context);
            Common::ErrorCode CreatePartitionQueryContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateReplicaQueryContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateServiceQueryContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateApplicationQueryContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateDeployedApplicationQueryContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateDeployedServicePackageQueryContext(
                QueryRequestContext & context);

            //
            // List queries
            //
            Common::ErrorCode CreateNodeQueryListContext(
                QueryRequestContext & context);
            Common::ErrorCode CreatePartitionQueryListContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateReplicaQueryListContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateServiceQueryListContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateApplicationQueryListContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateApplicationUnhealthyEvaluationContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateDeployedApplicationQueryListContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateDeployedApplicationsOnNodeQueryListContext(
                QueryRequestContext & context);
            Common::ErrorCode CreateDeployedServicePackageQueryListContext(
                QueryRequestContext & context);

            Common::ErrorCode passedThroughError_;
            EntityCacheManager & entityManager_;
            Query::QueryNames::Enum queryName_;
            ServiceModel::QueryArgumentMap queryArgs_;
            Transport::MessageUPtr reply_;
            int64 startTime_;
        };
    }
}

