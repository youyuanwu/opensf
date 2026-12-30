// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Management
{
    namespace RepairManager
    {
        class RepairTaskHealthCheckHelper
            : public Store::ReplicaActivityTraceComponent<Common::TraceTaskCodes::RepairManager>
        {
        private:
            DENY_COPY(RepairTaskHealthCheckHelper);            

        public:
            static RepairTaskHealthCheckState::Enum ComputeHealthCheckState(
                /* [in] */ Store::ReplicaActivityId const & replicaActivityId,
                /* [in] */ std::wstring const & taskId,
                /* [in] */ Common::DateTime const & lastErrorAt,
                /* [in] */ Common::DateTime const & lastHealthyAt,
                /* [in] */ Common::DateTime const & healthCheckStart,
                /* [in] */ Common::DateTime const & windowStart,
                /* [in] */ Common::TimeSpan const & timeout);
        };
    }
}
