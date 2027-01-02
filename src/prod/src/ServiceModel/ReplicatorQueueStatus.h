// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class ReplicatorQueueStatus
        : public Serialization::FabricSerializable
    {
    public:
        ReplicatorQueueStatus();

        ReplicatorQueueStatus(
            unsigned int queueUtilizationPercentage,
            decltype(FABRIC_REPLICATOR_QUEUE_STATUS::QueueMemorySize) queueMemorySize,
            FABRIC_SEQUENCE_NUMBER firstSequenceNumber,
            FABRIC_SEQUENCE_NUMBER completedSequenceNumber,
            FABRIC_SEQUENCE_NUMBER committedSequenceNumber,
            FABRIC_SEQUENCE_NUMBER lastSequenceNumber);

        ReplicatorQueueStatus(ReplicatorQueueStatus && other);

        ReplicatorQueueStatus const & operator = (ReplicatorQueueStatus && other);
        
        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_REPLICATOR_QUEUE_STATUS & publicResult) const ;

        Common::ErrorCode FromPublicApi(
            /* [in] */ FABRIC_REPLICATOR_QUEUE_STATUS & publicResult) ;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_06(
            queueUtilizationPercentage_,
            queueMemorySize_,
            firstSequenceNumber_, 
            completedSequenceNumber_, 
            committedSequenceNumber_, 
            lastSequenceNumber_);

    private:
        unsigned int queueUtilizationPercentage_;
        decltype(FABRIC_REPLICATOR_QUEUE_STATUS::QueueMemorySize) queueMemorySize_;
        FABRIC_SEQUENCE_NUMBER firstSequenceNumber_;
        FABRIC_SEQUENCE_NUMBER completedSequenceNumber_;
        FABRIC_SEQUENCE_NUMBER committedSequenceNumber_;
        FABRIC_SEQUENCE_NUMBER lastSequenceNumber_;

    public:
        static constexpr auto json_fields = std::tuple{
            "QueueUtilizationPercentage", Common::JsonWireMember<&ReplicatorQueueStatus::queueUtilizationPercentage_>{},
            "QueueMemorySize", Common::JsonWireMember<&ReplicatorQueueStatus::queueMemorySize_>{},
            "FirstSequenceNumber", Common::JsonWireMember<&ReplicatorQueueStatus::firstSequenceNumber_>{},
            "CompletedSequenceNumber", Common::JsonWireMember<&ReplicatorQueueStatus::completedSequenceNumber_>{},
            "CommittedSequenceNumber", Common::JsonWireMember<&ReplicatorQueueStatus::committedSequenceNumber_>{},
            "LastSequenceNumber", Common::JsonWireMember<&ReplicatorQueueStatus::lastSequenceNumber_>{}};
    };
}
