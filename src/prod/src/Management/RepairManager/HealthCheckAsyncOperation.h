// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Management
{
    namespace RepairManager
    {
        /// <summary>
        /// Class that does the actual health check. This is done when there are active repair tasks 
        /// that require health checks.
        /// </summary>
        class HealthCheckAsyncOperation :
            public Common::AsyncOperation,
            public Store::ReplicaActivityTraceComponent<Common::TraceTaskCodes::RepairManager>
        {
        public:

            HealthCheckAsyncOperation(
                RepairManagerServiceReplica & owner,                
                Store::ReplicaActivityId const & activityId,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent);

        protected:

            void OnStart(Common::AsyncOperationSPtr const& thisSPtr) override;

        private:

            void PerformHealthCheck(Common::AsyncOperationSPtr const & thisSPtr);
            void OnPerformHealthCheckComplete(
                Common::AsyncOperationSPtr const & operation,
                bool expectedCompletedSynchronously);

            bool HealthCheckAsyncOperation::ModifyHealthCheckStoreData(
                Common::ErrorCode clusterHealthError,
                bool isClusterHealthy,
                HealthCheckStoreData & healthCheckStoreData);

            void OnCommitComplete(
                Common::AsyncOperationSPtr const & operation,
                bool expectedCompletedSynchronously);

            void UpdateStore(Common::AsyncOperationSPtr const & thisSPtr, Common::ErrorCode clusterHealthError, bool isClusterHealthy);

            bool IsHealthCheckNeeded();

            RepairManagerServiceReplica & owner_;
        };
    }
}
