// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Diagnostics.IEventData.h"

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace Diagnostics
        {
            class ResourceUsageReportEventData : public IEventData
            {
            public:
                ResourceUsageReportEventData(Common::Guid const & ftId,
                    Federation::NodeInstance nodeInstance,
                    ReplicaRole::Enum replicaRole,
                    std::int64_t replicaId,
                    double cpuUsage,
                    std::int64_t memoryUsage,
                    double cpuUsageRaw,
                    std::int64_t memoryUsageRaw)
                    : ftId_(ftId),
                    nodeInstance_(nodeInstance.getId().ToString()),
                    replicaRole_(replicaRole),
                    replicaId_(replicaId),
                    cpuUsage_(cpuUsage),
                    memoryUsage_(memoryUsage),
                    cpuUsageRaw_(cpuUsageRaw),
                    memoryUsageRaw_(memoryUsageRaw),
                    IEventData(TraceEventType::ResourceUsageReport)
                {
                }

                __declspec (property(get = get_FtId)) const Common::Guid & FtId;
                const Common::Guid & get_FtId() const { return ftId_; }

                __declspec (property(get = get_NodeInstance)) const std::wstring & NodeInstance;
                const std::wstring & get_NodeInstance() const { return nodeInstance_; }

                __declspec (property(get = get_ReplicaRole)) ReplicaRole::Enum ReplicaRole;
                ReplicaRole::Enum get_ReplicaRole() const { return replicaRole_; }

                __declspec (property(get = get_ReplicaId)) std::int64_t ReplicaId;
                std::int64_t get_ReplicaId() const { return replicaId_; }

                __declspec (property(get = get_CpuUsage)) double CpuUsage;
                double get_CpuUsage() const { return cpuUsage_; }

                __declspec (property(get = get_MemoryUsage)) std::int64_t MemoryUsage;
                std::int64_t get_MemoryUsage() const { return memoryUsage_; }

                __declspec (property(get = get_CpuUsageRaw)) double CpuUsageRaw;
                double get_CpuUsageRaw() const { return cpuUsageRaw_; }

                __declspec (property(get = get_MemoryUsageRaw)) std::int64_t MemoryUsageRaw;
                std::int64_t get_MemoryUsageRaw() const { return memoryUsageRaw_; }

                std::shared_ptr<IEventData> Clone() const override
                {
                    return std::make_shared<ResourceUsageReportEventData>(*this);
                }

            private:
                Common::Guid const ftId_;
                std::wstring nodeInstance_;
                ReplicaRole::Enum replicaRole_;
                std::int64_t replicaId_;
                double cpuUsage_;
                std::int64_t memoryUsage_;
                double cpuUsageRaw_;
                std::int64_t memoryUsageRaw_;

            };
        }
    }
}
