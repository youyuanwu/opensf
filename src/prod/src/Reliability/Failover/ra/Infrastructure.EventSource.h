// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Diagnostics.IEventData.h"

#define DECLARE_RA_STRUCTURED_TRACE(trace_name, ...) Common::TraceEventWriter<__VA_ARGS__> trace_name

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace Infrastructure
        {
            class RAEventSource
            {
            public:

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleOpen,
                    std::wstring // node id
                    );

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleOpenFailed,
                    std::wstring, // node id
                    Common::ErrorCode);

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleOpenSuccess,
                    std::wstring, //node id
                    std::uint64_t
                    );
                
                DECLARE_RA_STRUCTURED_TRACE(LifeCycleCloseBegin,
                    std::wstring // node id
                    );

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleCloseEnd,
                    std::wstring // node id
                    );

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleRAIgnoringNodeUpAck,
                    std::wstring
                    );

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleNodeUpAckReceived,
                    std::wstring,
                    Common::StringLiteral,
                    Common::FabricVersionInstance, // node
                    Reliability::NodeUpAckMessageBody,
                    std::wstring
                    );

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleNodeUpAckProcessed,
                    std::wstring,
                    Common::StringLiteral);

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleNodeActivationStateChange,
                    std::wstring,
                    Node::NodeDeactivationInfo,
                    Reliability::FailoverManagerId);

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleNodeActivationMessageProcess,
                    std::wstring,
                    Node::NodeDeactivationInfo,
                    Reliability::FailoverManagerId,
                    Node::NodeDeactivationInfo,
                    Node::NodeDeactivationInfo,
                    std::wstring);

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleNodeUpgradingStateChange,
                    std::wstring,
                    bool);

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleNodeDeactivationProgress,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    Infrastructure::EntityEntryBaseList);

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleCloseReplicaInProgress,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    Infrastructure::EntityEntryBaseList);

                DECLARE_RA_STRUCTURED_TRACE(LifeCycleLastReplicaUpState,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    Node::PendingReplicaUploadTraceData);
                    
                DECLARE_RA_STRUCTURED_TRACE(GenerationSet, 
                    std::wstring, 
                    ReconfigurationAgentComponent::GenerationState,
                    Reliability::GenerationHeader,
                    std::wstring
                    );

                DECLARE_RA_STRUCTURED_TRACE(GenerationUpdateRejected,
                    std::wstring,
                    ReconfigurationAgentComponent::GenerationState,
                    Reliability::GenerationHeader,
                    std::wstring
                    );

                DECLARE_RA_STRUCTURED_TRACE(GenerationUpdate,
                    std::wstring,
                    Reliability::Epoch,                
                    std::wstring
                    );

                DECLARE_RA_STRUCTURED_TRACE(GenerationUploadingLfum,
                    std::wstring,
                    Reliability::GenerationHeader,
                    std::wstring,
                    std::vector<Reliability::FailoverUnitInfo>
                    );

                DECLARE_RA_STRUCTURED_TRACE(GenerationIgnoreMessage,
                    std::wstring,
                    std::wstring, // action,
                    Federation::NodeInstance, // from
                    Reliability::GenerationHeader, // generation header
                    ReconfigurationAgentComponent::GenerationState
                    );

                DECLARE_RA_STRUCTURED_TRACE(GenerationIgnoreLFUMUploadReply,
                    Federation::NodeInstance,
                    ReconfigurationAgentComponent::GenerationState,
                    Reliability::GenerationHeader
                    );

                DECLARE_RA_STRUCTURED_TRACE(GenerationUpdatedSendGeneration,
                    std::wstring,
                    ReconfigurationAgentComponent::GenerationState,
                    Reliability::GenerationHeader
                    );

                DECLARE_RA_STRUCTURED_TRACE(MessageReceive,
                    std::wstring,  // node instance id
                    std::wstring,  // action
                    Federation::NodeInstance, 
                    Transport::MessageId
                    );

                DECLARE_RA_STRUCTURED_TRACE(MessageProcessStart,
                    std::string,
                    Federation::NodeInstance,
                    std::wstring,
                    std::wstring,
                    Common::TraceCorrelatedEventBase,
                    FailoverUnit
                    );

                DECLARE_RA_STRUCTURED_TRACE(MessageIgnore,
                    std::wstring, // node id
                    Common::StringLiteral, // reason,
                    std::wstring, // action
                    Transport::MessageId);

                DECLARE_RA_STRUCTURED_TRACE(RAUnknownAction,
                    std::wstring, 
                    Federation::NodeInstance
                    );

                // the trace for a RA Failover unit is composed of multiple traces
                // this is the parent trace
                DECLARE_RA_STRUCTURED_TRACE(RAFailoverUnit,
                    std::uint16_t,
                    FailoverUnitTraceWriter,
                    std::vector<Replica>
                    );

                DECLARE_RA_STRUCTURED_TRACE(RAReplica,
                    std::uint16_t,
                    ReplicaTraceWriter);

                DECLARE_RA_STRUCTURED_TRACE(ProxyReplyMessageBody,
                    std::uint16_t, // context seq id
                    Reliability::FailoverUnitDescription, 
                    Reliability::ReplicaDescription, // local replica
                    std::vector<Reliability::ReplicaDescription>, // remote replicas                    
                    std::wstring, // message flags
                    ProxyErrorCode
                    );

                DECLARE_RA_STRUCTURED_TRACE(ProxyRequestMessageBody,
                    std::uint16_t, // context seq id
                    Reliability::FailoverUnitDescription, 
                    Reliability::ReplicaDescription, // local replica
                    std::vector<Reliability::ReplicaDescription>, // remote replicas
                    std::wstring, 
                    ProxyMessageFlags::Trace // flags
                    );

                DECLARE_RA_STRUCTURED_TRACE(ProxyUpdateServiceDescriptionReplyMessageBody,
                    std::uint16_t, // context seq id
                    Reliability::FailoverUnitDescription, 
                    Reliability::ServiceDescription,
                    Reliability::ReplicaDescription, // local replica
                    std::wstring // Error
                    );

                DECLARE_RA_STRUCTURED_TRACE(ServiceType,
                    std::wstring, // servicetypeid
                    Federation::NodeInstance,
                    ServiceModel::ServicePackageVersionInstance,
                    std::wstring,
                    int,
                    bool);

                DECLARE_RA_STRUCTURED_TRACE(HostingFindServiceTypeRegistrationCompleted,
                    std::wstring, // node instance
                    ServiceModel::ServiceTypeIdentifier, // type id
                    Common::ErrorCode, 
                    ServiceModel::ServicePackageVersionInstance, // in version instance
                    ServiceModel::ServicePackageVersionInstance, // out version instance
                    std::wstring, // host id
                    std::wstring // runtime id
                    );

                DECLARE_RA_STRUCTURED_TRACE(HostingServiceTypeRegistered,
                    std::wstring, // node instance
                    Hosting::HostingEventName::Trace,
                    ServiceModel::VersionedServiceTypeIdentifier, // VersionedServiceTypeId
                    std::wstring);

                DECLARE_RA_STRUCTURED_TRACE(HostingTerminateServiceHost,
                    std::wstring, // node instance
                    std::wstring, // host id
                    int, // PID);
                    Hosting::TerminateServiceHostReason::Trace,
                    std::wstring // activityId
                    );

                DECLARE_RA_STRUCTURED_TRACE(HostingIgnoreEvent,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    Common::StringLiteral // reason
                    );
                    
                DECLARE_RA_STRUCTURED_TRACE(HostingFinishEvent,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    Diagnostics::FilterEntityMapPerformanceData
                    );

                DECLARE_RA_STRUCTURED_TRACE(HostingProcessServiceTypeEvent,
                    std::wstring, // node instance
                    ServiceModel::ServiceTypeIdentifier,
                    ServiceTypeUpdateKind::Trace, // event type tag
                    ReconfigurationAgentComponent::Node::ServiceTypeUpdateResult::Trace, // result
                    std::uint64_t // sequence number
                    );

                DECLARE_RA_STRUCTURED_TRACE(HostingProcessPartitionEvent,
                    std::wstring, // node instance
                    PartitionId,
                    ServiceTypeUpdateKind::Trace, // event type tag
                    ReconfigurationAgentComponent::Node::ServiceTypeUpdateResult::Trace, // result
                    std::uint64_t // sequence number
                    );
            
                DECLARE_RA_STRUCTURED_TRACE(HostingProcessClosedEvent,
                    std::wstring, // node instance
                    Hosting::HostingEventName::Trace, // tag
                    std::wstring, // hostid
                    std::wstring, // runtimeid
                    std::wstring // activity id);
                    );

                DECLARE_RA_STRUCTURED_TRACE(HostingSendServiceTypeMessage,
                    std::wstring, // node instance
                    ServiceTypeUpdateKind::Trace, // tag
                    std::uint64_t);

                DECLARE_RA_STRUCTURED_TRACE(HostingSendPartitionNotificationMessage,
                    std::wstring, // node instance
                    std::uint64_t);

                DECLARE_RA_STRUCTURED_TRACE(HostingProcessServiceTypeReplyMessage,
                    std::wstring, // node instance
                    ServiceTypeUpdateKind::Trace, // event type tag
                    std::wstring,
                    std::uint64_t);

                DECLARE_RA_STRUCTURED_TRACE(HostingIgnoreStaleServiceTypeReplyMessage,
                    std::wstring, // node instance
                    ServiceTypeUpdateKind::Trace, // event type tag
                    std::wstring //tag
                    );

                DECLARE_RA_STRUCTURED_TRACE(ApplicationUpgradePrintServiceTypeStatus,
                    std::wstring,
                    ServiceModel::ServicePackageVersionInstance,
                    std::wstring);

                DECLARE_RA_STRUCTURED_TRACE(InvalidMessageDropped,
                    std::wstring, // node instance
                    Transport::MessageId,
                    std::wstring,
                    std::uint64_t);

                DECLARE_RA_STRUCTURED_TRACE(NodeActivationDeactivationMessageDrop,
                    std::wstring, // node instance
                    Transport::MessageId,
                    bool, // isActivate
                    std::int64_t);

                DECLARE_RA_STRUCTURED_TRACE(NodeActivationDeactivationDropBecauseStale,
                    std::wstring, // nodeinstance
                    Transport::MessageId,
                    bool, // isactivate
                    std::int64_t,
                    std::int64_t);

                DECLARE_RA_STRUCTURED_TRACE(HostingSendingReplicaUpMessage,
                    std::wstring, // node instance
                    Common::StringLiteral,
                    Reliability::ReplicaUpMessageBody
                    );

                DECLARE_RA_STRUCTURED_TRACE(ReportFaultCannotProcessDueToNotReady,
                    Common::Guid,
                    Federation::NodeInstance,
                    ReconfigurationAgentComponent::FailoverUnit
                    );

                DECLARE_RA_STRUCTURED_TRACE(ReportFaultProcessingBegin,
                    Common::Guid, // local activity id
                    std::wstring, // node instance id
                    Common::Guid, // partition id
                    std::int64_t, // replica id
                    Reliability::FaultType::Trace,
                    bool, // is force 
                    Common::ActivityDescription
                    );

                DECLARE_RA_STRUCTURED_TRACE(HostingSendingReplicaDownMessage,
                    std::wstring, // node instance
                    Reliability::ReplicaListMessageBody
                    );

                DECLARE_RA_STRUCTURED_TRACE(RetryTimerCreate, 
                    std::wstring,
                    Common::TimeSpan
                    );

                DECLARE_RA_STRUCTURED_TRACE(RetryTimerTryCancel,
                    std::wstring, // id
                    std::int64_t, // passed in seq number
                    std::int64_t // timer sequence number
                    );

                DECLARE_RA_STRUCTURED_TRACE(RetryTimerFire,
                    std::wstring // id
                    );

                DECLARE_RA_STRUCTURED_TRACE(RetryTimerSetCalled,
                    std::wstring, // id
                    std::int64_t, // current sequence number
                    Common::StringLiteral
                    );

                DECLARE_RA_STRUCTURED_TRACE(RetryTimerClosed,
                    std::wstring // id
                    );

                DECLARE_RA_STRUCTURED_TRACE(FMMessageRetry,
                    std::wstring, // node instance id
                    std::wstring, // activity id
                    Reliability::FailoverManagerId, // target fm
                    Diagnostics::FMMessageRetryPerformanceData
                    );

                DECLARE_RA_STRUCTURED_TRACE(ServiceLocationUpdate,
                    Common::Guid, // FT id
                    Federation::NodeInstance, // node instance
                    std::int64_t, // replica id
                    std::int64_t, // instance id
                    std::wstring, // new endpoint
                    std::wstring  // old endpoint
                    );

                DECLARE_RA_STRUCTURED_TRACE(ReplicatorLocationUpdate,
                    Common::Guid, // FT id
                    Federation::NodeInstance, // node instance
                    std::int64_t, // replica id
                    std::int64_t, // instance id
                    std::wstring, // new endpoint
                    std::wstring  // old endpoint
                    );

                DECLARE_RA_STRUCTURED_TRACE(SendMessageToFM,
                    std::string, // id
                    Federation::NodeInstance,
                    std::wstring, // activity id
                    std::wstring, // message
                    Common::TraceCorrelatedEventBase // body
                    );

                DECLARE_RA_STRUCTURED_TRACE(SendMessageToFMM,
                    std::string, // id
                    Federation::NodeInstance,
                    std::wstring, // activity id
                    std::wstring, // message
                    Common::TraceCorrelatedEventBase // body
                    );

                DECLARE_RA_STRUCTURED_TRACE(SendMessageToRA,
                    std::string, // id
                    Federation::NodeInstance, // source
                    std::wstring, // activity id
                    std::wstring, // message
                    Federation::NodeInstance, // target
                    Common::TraceCorrelatedEventBase // body
                    );

                DECLARE_RA_STRUCTURED_TRACE(SendMessageToRAP,
                    std::string, // id
                    Federation::NodeInstance,
                    std::wstring, // activity id
                    std::wstring, // message
                    std::wstring, // host id
                    int,
                    Common::TraceCorrelatedEventBase // body
                    );

                DECLARE_RA_STRUCTURED_TRACE(SendNonFTMessageToFM,
                    std::wstring, // node inst
                    std::wstring, // activity id
                    std::wstring, // message
                    Reliability::FailoverManagerId, 
                    Common::TraceCorrelatedEventBase // body
                    );

                DECLARE_RA_STRUCTURED_TRACE(EntityJobItemTraceInformation,
                    std::uint16_t, // id
                    std::wstring, // trace metadata
                    JobItemName::Trace,
                    std::wstring // activityId
                    );

                DECLARE_RA_STRUCTURED_TRACE(EntityDeleted,
                    std::string, // id
                    Federation::NodeInstance,
                    Common::ErrorCode, // commit result
                    std::vector<Infrastructure::EntityJobItemTraceInformation>
                    );

                DECLARE_RA_STRUCTURED_TRACE(FTUpdate,
                    Common::Guid,
                    Federation::NodeInstance,
                    FailoverUnit,
                    std::vector<Infrastructure::EntityJobItemTraceInformation>,
                    Common::ErrorCode,
                    Diagnostics::ScheduleEntityPerformanceData,
                    Diagnostics::ExecuteEntityJobItemListPerformanceData,
                    Diagnostics::CommitEntityPerformanceData
                    );

                DECLARE_RA_STRUCTURED_TRACE(ReplicaUpReplyAction,
                    std::string,
                    Federation::NodeInstance,
                    std::wstring,
                    bool, // is dropped list
                    Reliability::FailoverUnitDescription,
                    std::vector<Reliability::ReplicaInfo>);

                DECLARE_RA_STRUCTURED_TRACE(MessageAction,
                    std::string,
                    Federation::NodeInstance,
                    std::wstring, // activity id
                    std::wstring, // action
                    Common::TraceCorrelatedEventBase
                    );


                DECLARE_RA_STRUCTURED_TRACE(FTJobItemDroppingMessageBecauseEntryNotFound,
                    Common::Guid, // fuid
                    Federation::NodeInstance, // node instance
                    std::wstring, // activity id
                    std::wstring, // action
                    Common::TraceCorrelatedEventBase
                    );

                DECLARE_RA_STRUCTURED_TRACE(FTJobItemDroppingMessageBecauseRANotReady,
                    Common::Guid, // fuid
                    Federation::NodeInstance, // node instance
                    std::wstring, // activity id
                    std::wstring, // action
                    Common::TraceCorrelatedEventBase
                    );                


                DECLARE_RA_STRUCTURED_TRACE(BackgroundWorkManagerDroppingWork,
                    std::wstring, // id
                    std::wstring, // request activity id
                    Common::StringLiteral // tag
                    );

                DECLARE_RA_STRUCTURED_TRACE(BackgroundWorkManagerProcess,
                    std::wstring, // id
                    std::wstring // activity id
                    );

                DECLARE_RA_STRUCTURED_TRACE(BackgroundWorkManagerOnComplete,
                    std::wstring, // id
                    std::wstring // activity id
                    );

                DECLARE_RA_STRUCTURED_TRACE(MultipleFTWorkBegin,
                    std::wstring, // id
                    std::wstring, // activity id
                    std::uint64_t
                    );

                DECLARE_RA_STRUCTURED_TRACE(MultipleFTWorkCompletionCallbackEnqueued,
                    std::wstring, // id
                    std::wstring // activity id
                    );

                DECLARE_RA_STRUCTURED_TRACE(MultipleFTWorkComplete,
                    std::wstring, // id
                    std::wstring  // activity id
                    );

                DECLARE_RA_STRUCTURED_TRACE(MultipleFTWorkLifecycle,
                    std::wstring, // activity id
                    Common::StringLiteral // tag
                    );

                DECLARE_RA_STRUCTURED_TRACE(FTSetOperation,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    std::string, // name
                    bool, // tag
                    std::uint64_t // count
                    );

                DECLARE_RA_STRUCTURED_TRACE(UpgradeStateMachineEnterState,
                    std::wstring, // node instance
                    std::wstring,
                    Upgrade::UpgradeStateName::Trace, // current state
                    Upgrade::UpgradeStateName::Trace // target
                    );

                DECLARE_RA_STRUCTURED_TRACE(UpgradeStateMachineOnTimer,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    Upgrade::UpgradeStateName::Trace, // current state
                    Upgrade::UpgradeStateName::Trace
                    );

                DECLARE_RA_STRUCTURED_TRACE(UpgradeMessageProcessorClose,
                    std::wstring // node instance
                    );

                DECLARE_RA_STRUCTURED_TRACE(UpgradeAsyncOperationStateChange,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    Common::StringLiteral, // tag
                    Upgrade::UpgradeStateName::Trace, // operation name
                    Common::ErrorCode, // error
                    std::uintptr_t
                    );

                DECLARE_RA_STRUCTURED_TRACE(UpgradeCloseCompletionCheckResult,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    std::uint64_t, // still open fts
                    Infrastructure::EntityEntryBaseList, // FTs to be closed
                    Infrastructure::EntityEntryBaseList // FTs to be dropped
                    );

                DECLARE_RA_STRUCTURED_TRACE(UpgradeReplicaDownCompletionCheckResult,
                    std::wstring, // node instance
                    std::wstring, // activity Id
                    std::uint64_t, // still pending count
                    std::vector<FailoverUnitId> // pending
                    );

                DECLARE_RA_STRUCTURED_TRACE(FabricUpgradeValidateDecision,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    bool
                    );
                
                DECLARE_RA_STRUCTURED_TRACE(UpgradeLifeCycle,
                    std::wstring, // node instance
                    std::wstring, // activity Id
                    Common::StringLiteral, // tag
                    Common::TraceCorrelatedEventBase);

                DECLARE_RA_STRUCTURED_TRACE(FabricUpgrade,
                    std::uint16_t,
                    std::wstring,
                    bool,
                    ServiceModel::FabricUpgradeSpecification);

                DECLARE_RA_STRUCTURED_TRACE(ApplicationUpgrade,
                    std::uint16_t,
                    std::wstring,
                    ServiceModel::ApplicationUpgradeSpecification);

                DECLARE_RA_STRUCTURED_TRACE(UpgradeMessageProcessorAction,
                    std::wstring, // node instance
                    Common::StringLiteral, // source
                    Common::StringLiteral, // tag
                    std::uint64_t, // incoming cancel instance id
                    std::wstring, // incoming upgrade message
                    std::uint64_t, // current cancel instance id
                    std::wstring,  // current
                    Upgrade::UpgradeStateName::Trace // current state
                    );

                DECLARE_RA_STRUCTURED_TRACE(UpgradeStaleMessage,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    Common::FabricVersionInstance, // fabric version
                    ServiceModel::FabricUpgradeSpecification // upgrade spec
                    );

                DECLARE_RA_STRUCTURED_TRACE(UpgradePrintAnalyzeResult,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    Common::ErrorCode, // error code
                    std::uint64_t // count
                    );

                DECLARE_RA_STRUCTURED_TRACE(ReplicaHealth,
                    Common::Guid, // fuid
                    Federation::NodeInstance, 
                    Health::ReplicaHealthEvent::Trace, // state
                    Common::ErrorCode,
                    std::uint64_t,
                    std::uint64_t);

                DECLARE_RA_STRUCTURED_TRACE(QueryResponse,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    Common::ErrorCode, // error
                    std::uint64_t // count
                    );

                DECLARE_RA_STRUCTURED_TRACE(DeployedReplicaDetailQueryResponse,
                    std::wstring, // node instance
                    std::wstring, // activity id
                    std::wstring // result
                    );

                // Eventually we shall deprecate this Query channel one in favor of Operational channel.
                DECLARE_RA_STRUCTURED_TRACE(ReconfigurationCompleted,
                    Common::Guid,
                    std::wstring,
                    std::wstring, // node id
                    std::wstring, // ServiceType
                    Reliability::Epoch, 
                    ReconfigurationType::Trace, 
                    ReconfigurationResult::Trace, 
                    Diagnostics::ReconfigurationPerformanceData
                    );

                DECLARE_RA_STRUCTURED_TRACE(ReconfigurationCompletedOperational,
                    Common::Guid, // eventInstanceId
                    Common::Guid, // partitionId
                    std::wstring, // nodeName
                    std::wstring, // node id
                    std::wstring, // ServiceType
                    Reliability::Epoch,
                    ReconfigurationType::Trace,
                    ReconfigurationResult::Trace,
                    Diagnostics::ReconfigurationPerformanceData
                    );

                DECLARE_RA_STRUCTURED_TRACE(ReconfigurationSlow,
                    Common::Guid, // ft id
                    std::wstring, // node instance
                    std::wstring, // reconfiguration phase
                    std::wstring  // details
                    );

                DECLARE_RA_STRUCTURED_TRACE(ResourceUsageReportExclusiveHost,
                    Common::Guid, // partition id
                    std::int64_t, // replica id
                    ReplicaRole::Trace, // replica rolerep
                    std::wstring, // node instance
                    double, // cpu usage weighted average
                    std::int64_t,  // memory usage weighted average
                    double, // cpu usage raw
                    std::int64_t // memory usage raw
                    );

                DECLARE_RA_STRUCTURED_TRACE(ReplicaStateChange,
                    std::wstring, // node instance id
                    Common::Guid, // partition id
                    std::int64_t, // replica id
                    Reliability::Epoch,
                    ReplicaLifeCycleState::Trace,
                    ReplicaRole::Trace,
                    Common::ActivityDescription
                    );

                RAEventSource();

                static Common::Global<RAEventSource> Events;

                void TraceEventData(Diagnostics::IEventData const&& eventData, std::wstring const & nodeName);

            };
        }
    }
}
