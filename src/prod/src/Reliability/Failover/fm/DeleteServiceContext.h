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
        class DeleteServiceContext : public BackgroundThreadContext
        {
            DENY_COPY(DeleteServiceContext);

        public:
            DeleteServiceContext(std::wstring const & serviceName, std::uint64_t serviceInstance);

            virtual BackgroundThreadContextUPtr CreateNewContext() const;

            virtual void Process(FailoverManager const& fm, FailoverUnit const& failoverUnit);

            virtual void Merge(BackgroundThreadContext const & context);

            virtual bool ReadyToComplete();

            virtual void Complete(FailoverManager & fm, bool isContextCompleted, bool isEnumerationAborted);

        private:
            std::wstring serviceName_;
            std::uint64_t serviceInstance_;

            int failoverUnitCount_;
            FailoverUnitId failoverUnitId_;
        };
    }
}
