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
                Store::ReplicaActivityId const & replicaActivityId,
                std::wstring const & taskId,
                Common::DateTime const & lastErrorAt,
                Common::DateTime const & lastHealthyAt,
                Common::DateTime const & healthCheckStart,
                Common::DateTime const & windowStart,
                Common::TimeSpan const & timeout);
        };
    }
}
