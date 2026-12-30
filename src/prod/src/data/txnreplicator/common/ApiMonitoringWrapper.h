// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

namespace TxnReplicator
{
    class ApiMonitoringWrapper final
        : public KObject<ApiMonitoringWrapper>
        , public KShared<ApiMonitoringWrapper>
        , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::TR>
    {
        K_FORCE_SHARED(ApiMonitoringWrapper)

        class ApiMonitoringComponent;
        typedef std::shared_ptr<ApiMonitoringComponent> ApiMonitoringComponentSPtr;

    public:
        __declspec(property(get = get_Component)) ApiMonitoringComponentSPtr Component;
        ApiMonitoringComponentSPtr get_Component() const
        {
            return component_;
        }

        static ApiMonitoringWrapper::SPtr Create(
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
            /* [in] */ Common::TimeSpan const & scanInterval,
            /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
            /* [in] */ KAllocator & allocator);

        static Common::ApiMonitoring::ApiCallDescriptionSPtr GetApiCallDescriptionFromName(
            /* [in] */ Data::Utilities::PartitionedReplicaId & partitionedReplicaId,
            /* [in] */ Common::ApiMonitoring::ApiNameDescription const & nameDesc,
            /* [in] */ Common::TimeSpan const & slowApiTime);
    private:

        class ApiMonitoringComponent final
            : public Common::ComponentRoot
        {
        public:

            static ApiMonitoringComponentSPtr Create(
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ Common::TimeSpan const & scanInterval,
                /* [in] */ ::FABRIC_REPLICA_ID const & endpointUniqueId_,
                /* [in] */ Common::Guid const & partitionId_);

            static Common::ApiMonitoring::ApiCallDescriptionSPtr GetApiCallDescriptionFromName(
                /* [in] */ Data::Utilities::PartitionedReplicaId & partitionedReplicaId,
                /* [in] */ Common::ApiMonitoring::ApiNameDescription const & nameDesc,
                /* [in] */ Common::TimeSpan const & slowApiTime);

            void StartMonitoring(
                /* [in] */ Common::ApiMonitoring::ApiCallDescriptionSPtr const & desc);

            void StopMonitoring(
                /* [in] */ Common::ApiMonitoring::ApiCallDescriptionSPtr const & desc,
                /* [in] */ Common::ErrorCode const & errorCode);

            void Open(
                /* [in] */ Common::TimeSpan const & timeSpan);

            ~ApiMonitoringComponent();
            void Close();
        private:

            ApiMonitoringComponent(
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ ::FABRIC_REPLICA_ID const & endpointUniqueId_,
                /* [in] */ Common::Guid const & partitionId_);

            void SlowHealthCallback(Common::ApiMonitoring::MonitoringHealthEventList const & slowList);
            void ClearSlowHealth(Common::ApiMonitoring::MonitoringHealthEventList const & slowList);
            static void ReportHealth(
                const std::wstring traceId,
                FABRIC_HEALTH_STATE toReport,
                Common::ApiMonitoring::MonitoringHealthEvent const & monitoringEvent,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr healthClient);

            Data::Utilities::PartitionedReplicaId::SPtr partitionedReplicaId_;
            std::mutex lock_;
            Common::ApiMonitoring::MonitoringComponentUPtr monitor_;
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr healthClient_;
            bool isActive_;
            ::FABRIC_REPLICA_ID const endpointUniqueId_;
            Common::Guid const partitionId_;
        };

        ApiMonitoringWrapper(
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
            /* [in] */ Common::TimeSpan const & scanInterval,
            /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId);

        ApiMonitoringComponentSPtr component_;
    };
}
