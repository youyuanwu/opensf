// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace FailoverManagerComponent
    {
        class ServiceCache::RemoveFromDisabledNodesAsyncOperation : public Common::AsyncOperation
        {
            DENY_COPY(RemoveFromDisabledNodesAsyncOperation);

        public:

            RemoveFromDisabledNodesAsyncOperation(
                ServiceCache & serviceCache,
                std::uint64_t sequenceNumber,
                Federation::NodeId const& nodeId,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& parent);

            ~RemoveFromDisabledNodesAsyncOperation();

            static Common::ErrorCode End(Common::AsyncOperationSPtr const& operation);

        protected:

            void OnStart(Common::AsyncOperationSPtr const& thisSPtr) override;

        private:

            void OnUpdateServiceTypeCompleted(
                Common::AsyncOperationSPtr const& operation,
                Common::ErrorCode error);

            ServiceCache & serviceCache_;

            std::uint64_t sequenceNumber_;
            Federation::NodeId nodeId_;

            Common::atomic_uint64 pendingCount_;
            Common::FirstErrorTracker errorTracker_;
        };
    }
}
