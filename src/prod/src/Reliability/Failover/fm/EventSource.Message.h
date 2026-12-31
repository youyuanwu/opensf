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
        class MessageEventSource
        {
        public:
        
            Common::TraceEventWriter<std::wstring, std::wstring, std::wstring, std::uint64_t> MessageReceived;

            Common::TraceEventWriter<Federation::NodeId, Common::ActivityId, std::int64_t, std::wstring> DeactivateNodeRequest;
            Common::TraceEventWriter<Federation::NodeId, Common::ActivityId, Common::ErrorCode> DeactivateNodeReply;
            Common::TraceEventWriter<Common::ActivityId, Federation::NodeId> NodeStateRemovedRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> NodeStateRemovedReply;
            
            Common::TraceEventWriter<Federation::NodeId, Common::ActivityId, std::int64_t> ActivateNodeRequest;
            Common::TraceEventWriter<Federation::NodeId, Common::ActivityId, Common::ErrorCode> ActivateNodeReply;
            
            Common::TraceEventWriter<Common::ActivityId> RecoverPartitionsRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> RecoverPartitionsReply;
            Common::TraceEventWriter<Common::ActivityId, FailoverUnitId> RecoverPartitionRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> RecoverPartitionReply;
            Common::TraceEventWriter<Common::ActivityId, std::wstring> RecoverServicePartitionsRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> RecoverServicePartitionsReply;
            Common::TraceEventWriter<Common::ActivityId> RecoverSystemPartitionsRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> RecoverSystemPartitionsReply;

            Common::TraceEventWriter<Common::ActivityId, std::wstring, std::uint64_t> CreateServiceRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> CreateServiceReply;
            Common::TraceEventWriter<Common::ActivityId, std::wstring, std::uint64_t, std::uint64_t> UpdateServiceRequest;
            Common::TraceEventWriter<Common::ActivityId, std::wstring> UpdateSystemServiceRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> UpdateServiceReply;
            Common::TraceEventWriter<Common::ActivityId, std::wstring, std::uint64_t, bool> DeleteServiceRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> DeleteServiceReply;
            Common::TraceEventWriter<Common::ActivityId, std::wstring> ServiceDescriptionRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> ServiceDescriptionReply;
            Common::TraceEventWriter<Common::ActivityId, ServiceModel::ApplicationIdentifier, std::uint64_t> CreateApplicationRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> CreateApplicationReply;
            Common::TraceEventWriter<Common::ActivityId, ServiceModel::ApplicationIdentifier, std::uint64_t> DeleteApplicationRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> DeleteApplicationReply;
            Common::TraceEventWriter<Transport::MessageId, Federation::NodeInstance, std::uint64_t> ServiceTypeEnabledRequest;
            Common::TraceEventWriter<Transport::MessageId, Common::ErrorCode> ServiceTypeEnabledReply;
            Common::TraceEventWriter<Transport::MessageId, Federation::NodeInstance, std::uint64_t> ServiceTypeDisabledRequest;
            Common::TraceEventWriter<Transport::MessageId, Common::ErrorCode> ServiceTypeDisabledReply;
            Common::TraceEventWriter<Transport::MessageId, Federation::NodeInstance, std::uint64_t> PartitionNotification;
            Common::TraceEventWriter<Transport::MessageId, Common::ErrorCode> PartitionNotificationReply;

            Common::TraceEventWriter<std::wstring, Transport::MessageId, std::wstring, std::uint64_t> InvalidMessageDropped;
            
            Common::TraceEventWriter<Common::ActivityId, std::wstring> ResolutionRequest;
            Common::TraceEventWriter<Common::ActivityId, std::wstring, std::uint64_t> ResolutionReply;

            Common::TraceEventWriter<Common::ActivityId> QueryRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> QueryReply;
            
            Common::TraceEventWriter<Transport::MessageId, Federation::NodeInstance, ServiceTypeNotificationRequestMessageBody> ServiceTypeNotificationRequest;
            Common::TraceEventWriter<Transport::MessageId, Federation::NodeInstance, ServiceTypeNotificationReplyMessageBody> ServiceTypeNotificationReply;
            Common::TraceEventWriter<ServiceModel::ServiceTypeIdentifier, Common::ErrorCode> ServiceTypeNotificationFailure;
            Common::TraceEventWriter<Common::ActivityId, ServiceModel::ApplicationIdentifier, std::uint64_t, std::uint64_t> UpdateApplicationRequest;
            Common::TraceEventWriter<Common::ActivityId, Common::ErrorCode> UpdateApplicationReply;

            Common::TraceEventWriter<std::wstring, Federation::NodeInstance, ReplicaListMessageBody> ReplicaDown;
            Common::TraceEventWriter<std::wstring, Federation::NodeInstance, ReplicaListMessageBody> ReplicaDownReply;
            Common::TraceEventWriter<std::wstring, Federation::NodeInstance, size_t, FailoverUnitId> ReplicaDownTimeout;
            
            Common::TraceEventWriter<Common::Guid, ReplicaDescription> FTReplicaDownReceive;
            Common::TraceEventWriter<Common::Guid, Federation::NodeInstance> FTReplicaDownProcess;
            Common::TraceEventWriter<std::wstring, std::int64_t> SlowMessageProcess;
            
            MessageEventSource(Common::TraceTaskCodes::Enum id);

        };
    }
}
