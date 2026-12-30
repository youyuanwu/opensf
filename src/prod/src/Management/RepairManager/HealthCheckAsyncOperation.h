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

            void PerformHealthCheck(/* [in] */ Common::AsyncOperationSPtr const & thisSPtr);
            void OnPerformHealthCheckComplete(
                /* [in] */ Common::AsyncOperationSPtr const & operation,
                /* [in] */ bool expectedCompletedSynchronously);

            bool HealthCheckAsyncOperation::ModifyHealthCheckStoreData(
                /* [in] */ Common::ErrorCode clusterHealthError,
                /* [in] */ bool isClusterHealthy,
                /* [in][out] */ HealthCheckStoreData & healthCheckStoreData);

            void OnCommitComplete(
                /* [in] */ Common::AsyncOperationSPtr const & operation,
                /* [in] */ bool expectedCompletedSynchronously);

            void UpdateStore(/* [in] */ Common::AsyncOperationSPtr const & thisSPtr, /* [in] */ Common::ErrorCode clusterHealthError, /* [in] */ bool isClusterHealthy);

            bool IsHealthCheckNeeded();

            RepairManagerServiceReplica & owner_;
        };
    }
}
