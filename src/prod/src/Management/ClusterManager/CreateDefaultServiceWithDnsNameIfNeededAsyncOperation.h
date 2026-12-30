// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

// This async operation encapsulates default service creation with DNS name (if needed) logic.
// This will be used by both create and upgrade application workflows.
// Both ensure that they(Owner) remain valid for the lifetime of this async operation. 
// Passed Service context also remains valid for the lifetime of async operation as it is owned by the owner. 
// For more details refer following functions: 
//   a. ProcessApplicationUpgradeContextAsyncOperation::CreateDefaultServices
//   b. ProcessApplicationContextAsyncOperation::CreateServices

namespace Management
{
    namespace ClusterManager
    {
        class CreateDefaultServiceWithDnsNameIfNeededAsyncOperation : public Common::TimedAsyncOperation
        {
            DENY_COPY(CreateDefaultServiceWithDnsNameIfNeededAsyncOperation);

        public:
            CreateDefaultServiceWithDnsNameIfNeededAsyncOperation(
                ServiceContext const &defaultServiceContext,
                /* [in] */ ProcessRolloutContextAsyncOperationBase &owner,
                Common::ActivityId const &activityId,
                Common::TimeSpan timeout,
                Common::AsyncCallback callback,
                Common::AsyncOperationSPtr const &parent);

            static Common::ErrorCode End(Common::AsyncOperationSPtr const &operation);

        protected:
            void OnStart(Common::AsyncOperationSPtr const &thisSPtr);

        private:
            void OnCreateDnsNameComplete(Common::AsyncOperationSPtr const &operation, bool expectedCompletedSynchronously);
            void OnCreateServiceComplete(Common::AsyncOperationSPtr const &operation, bool expectedCompletedSynchronously);

        private:
            const ServiceContext &defaultServiceContext_;
            ProcessRolloutContextAsyncOperationBase &owner_;
            const Common::ActivityId activityId_;
        };
    }
}

