// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace ReliabilityUnitTest
        {
            class HealthSubsystemWrapperStub : public Health::IHealthSubsystemWrapper
            {
            public:
                struct ReplicaHealthEventInfo
                {
                    ReplicaHealthEventInfo(Health::HealthReportDescriptorBase const && desc) : Descriptor(desc)
                    {
                    }

                    Reliability::FailoverUnitId FTId;
                    std::uint64_t ReplicaId;
                    std::uint64_t InstanceId;
                    Health::ReplicaHealthEvent::Enum Type;
                    bool IsStateful;
                    Health::HealthReportDescriptorBase const & Descriptor;
                };

                __declspec(property(get = get_ReplicaHealthEvents)) std::vector<ReplicaHealthEventInfo> & ReplicaHealthEvents;
                std::vector<ReplicaHealthEventInfo> & get_ReplicaHealthEvents()  { return replicaHealthEvents_; }

                Common::ErrorCode ReportStoreProviderEvent(ServiceModel::HealthReport &&)
                {
                    return Common::ErrorCodeValue::Success;
                }

                Common::ErrorCode ReportReplicaEvent(
                    Health::ReplicaHealthEvent::Enum type,
                    Reliability::FailoverUnitId const & ftId,
                    bool isStateful,
                    std::uint64_t replicaId,
                    std::uint64_t instanceId,
                    Health::HealthReportDescriptorBase const & descriptor) override
                {
                    ReplicaHealthEventInfo info (std::move(descriptor));
                    info.Type = type;
                    info.FTId = ftId;
                    info.ReplicaId = replicaId;
                    info.InstanceId = instanceId;
                    info.IsStateful = isStateful;

                    replicaHealthEvents_.push_back(info);

                    return Common::ErrorCodeValue::Success;
                }

                void SendToHealthManager(
                    Transport::MessageUPtr && messagePtr,
                    Transport::IpcReceiverContextUPtr && context) override
                {
                    (void)messagePtr;
                    (void)context;
                }

            private:
                std::vector<ReplicaHealthEventInfo> replicaHealthEvents_;
            };

            class PerfTestHealthSubsystemWrapperStub : public Health::IHealthSubsystemWrapper
            {
            public:
                Common::ErrorCode ReportStoreProviderEvent(ServiceModel::HealthReport &&)
                {
                    return Common::ErrorCodeValue::Success;
                }

                Common::ErrorCode ReportReplicaEvent(
                    Health::ReplicaHealthEvent::Enum ,
                    Reliability::FailoverUnitId const & ,
                    bool ,
                    std::uint64_t ,
                    std::uint64_t ,
                    Health::HealthReportDescriptorBase const &) override
                {
                    return Common::ErrorCodeValue::Success;
                }

                void SendToHealthManager(
                    Transport::MessageUPtr && messagePtr,
                    Transport::IpcReceiverContextUPtr && context) override
                {
                    (void)messagePtr;
                    (void)context;
                }
            };
        }
    }
}

