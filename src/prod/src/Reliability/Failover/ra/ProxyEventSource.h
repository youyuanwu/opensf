// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        #define DECLARE_RAP_STRUCTURED_TRACE(trace_name, ...) Common::TraceEventWriter<__VA_ARGS__> trace_name

        class RAPEventSource
        {
            public:

                DECLARE_RAP_STRUCTURED_TRACE(UpdateAccessStatus,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    int64, // replicaId
                    AccessStatus::Trace, // read status
                    AccessStatus::Trace // write status
                    );

                DECLARE_RAP_STRUCTURED_TRACE(FUPPreTrace,
                    Common::Guid,
                    ReconfigurationAgentProxyId,
                    Common::ApiMonitoring::InterfaceName::Trace,
                    Common::ApiMonitoring::ApiName::Trace,
                    Reliability::ReconfigurationAgentComponent::FailoverUnitProxy
                    );

                DECLARE_RAP_STRUCTURED_TRACE(FUPPreTraceWithData,
                    Common::Guid,
                    ReconfigurationAgentProxyId,
                    Common::ApiMonitoring::InterfaceName::Trace,
                    Common::ApiMonitoring::ApiName::Trace,
                    Common::TraceCorrelatedEventBase,
                    Reliability::ReconfigurationAgentComponent::FailoverUnitProxy);

                DECLARE_RAP_STRUCTURED_TRACE(LifeCycleDestructor,                    
                    ReconfigurationAgentProxyId
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LifeCycleOpened,
                    ReconfigurationAgentProxyId
                    );              

                DECLARE_RAP_STRUCTURED_TRACE(LifeCycleClosing,
                    ReconfigurationAgentProxyId
                    );              

                DECLARE_RAP_STRUCTURED_TRACE(LifeCycleAborting,
                    ReconfigurationAgentProxyId
                    ); 

                DECLARE_RAP_STRUCTURED_TRACE(MessageDropNotOpen,
                    ReconfigurationAgentProxyId,
                    std::wstring  // action
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageDropEnqueueFailed,
                    ReconfigurationAgentProxyId,
                    std::wstring // action
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageDropInvalidWorkInProgress,
                    ReconfigurationAgentProxyId,
                    std::wstring // action
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageDropStale,
                    ReconfigurationAgentProxyId,
                    std::wstring, // action
                    Common::TraceCorrelatedEventBase, // body
                    Reliability::ReconfigurationAgentComponent::FailoverUnitProxy
                    );

                DECLARE_RAP_STRUCTURED_TRACE(CancelPendingOperations,
                    ReconfigurationAgentProxyId,
                    std::wstring // action
                    );

                DECLARE_RAP_STRUCTURED_TRACE(RAPFailoverUnitContext,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    std::wstring, // action
                    Common::TraceCorrelatedEventBase, // body
                    Reliability::ReconfigurationAgentComponent::FailoverUnitProxy // post state
                    );

               DECLARE_RAP_STRUCTURED_TRACE(ProxyMessageReceived,
                    ReconfigurationAgentProxyId,
                    std::wstring,  // action
                    std::wstring);

                DECLARE_RAP_STRUCTURED_TRACE(ReplicaProxy,
                    uint16, // context seq id
                    ReplicaProxyStates::Trace, // failover unit proxy state
                    ReplicaProxyStates::Trace, // replicator state
                    char, 
                    Common::DateTime, // state update time
                    Reliability::ReplicaDescription
                    );

                DECLARE_RAP_STRUCTURED_TRACE(OperationManagerCancelOperations,
                    std::string // operations
                    );

                DECLARE_RAP_STRUCTURED_TRACE(ActionListStart,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    ProxyActionsListTypes::Trace // action list name
                    );

                DECLARE_RAP_STRUCTURED_TRACE(ActionListEnd,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    ProxyActionsListTypes::Trace // actions                    
                    );

                DECLARE_RAP_STRUCTURED_TRACE(Action,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    ProxyActions::Trace, // action 
                    ProxyActionsListTypes::Trace // action list name
                    );

                DECLARE_RAP_STRUCTURED_TRACE(ActionFailure,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    ProxyActions::Trace, // action 
                    std::wstring, // error
                    ProxyActionsListTypes::Trace // action list name
                    );

                DECLARE_RAP_STRUCTURED_TRACE(ActionDataLoss,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    Reliability::Epoch, // pcEpoch
                    Reliability::Epoch // ccEpoch
                    );

                DECLARE_RAP_STRUCTURED_TRACE(CloseServiceReplicatorRoleMismatch,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId
                    );

                DECLARE_RAP_STRUCTURED_TRACE(CloseExecutingNextStep,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    int // next step
                    );

                DECLARE_RAP_STRUCTURED_TRACE(CloseMarkingFinished,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId
                    );

                DECLARE_RAP_STRUCTURED_TRACE(CloseOperationFailed,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    Common::StringLiteral, // operation
                    int // err
                    );

                DECLARE_RAP_STRUCTURED_TRACE(FailoverUnitProxyDestructor,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    int64, // replica description
                    int64 // instance id
                    );

                DECLARE_RAP_STRUCTURED_TRACE(FailoverUnitProxyAbort,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    Common::StringLiteral // tag (replica/instance)
                    );

                DECLARE_RAP_STRUCTURED_TRACE(FailoverUnitProxyAbortServiceIsNull,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    Common::StringLiteral // tag (replica/instance)
                    );
                    
                DECLARE_RAP_STRUCTURED_TRACE(FailoverUnitProxyCancel,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    std::wstring  // current
                    );     

                DECLARE_RAP_STRUCTURED_TRACE(FailoverUnitProxyInvalidStateForReportLoad,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    FailoverUnitProxyStates::Trace // current state
                    );     

                DECLARE_RAP_STRUCTURED_TRACE(FailoverUnitProxyInvalidStateForReportFault,
                    Common::Guid, // id - fuid
                    ReconfigurationAgentProxyId,
                    FailoverUnitProxyStates::Trace // current state
                    );     

                DECLARE_RAP_STRUCTURED_TRACE(SFPartitionLeaseExpiredStatus,
                    Common::StringLiteral,
                    AccessStatus::Trace,
                    AccessStatus::Trace
                    );

                DECLARE_RAP_STRUCTURED_TRACE(SFPartitionCreatingReplicator,
                    int64
                    );

                DECLARE_RAP_STRUCTURED_TRACE(SFPartitionInvalidReplica,
                    int64
                    );

                DECLARE_RAP_STRUCTURED_TRACE(SFPartitionReplicaAlreadyOpen,
                    int64,
                    bool,
                    bool
                    );

                DECLARE_RAP_STRUCTURED_TRACE(SFPartitionCouldNotGetFUP,
                    int64
                    );

                DECLARE_RAP_STRUCTURED_TRACE(SFPartitionFailedToCreateReplicator,
                    int64,
                    int
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LFUPM,
                    uint16, // context seq id
                    ReconfigurationAgentProxyId,
                    size_t, 
                    size_t,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LoadReportingOpen,
                    ReconfigurationAgentProxyId,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LoadReportingClose,
                    ReconfigurationAgentProxyId,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LoadReportingSetTimer,
                    ReconfigurationAgentProxyId,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LoadReportingUpdateTimer,
                    ReconfigurationAgentProxyId,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LoadReportingReportCallback,
                    ReconfigurationAgentProxyId,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LoadReportingAddLoad,
                    ReconfigurationAgentProxyId,
                    size_t, 
                    Common::Guid, // fuid
                    ReplicaRole::Trace, // replicarole
                    std::wstring, // metricname
                    uint          // metricvalue
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LoadReportingInvalidLoad,
                    ReconfigurationAgentProxyId,
                    Common::Guid, // fuid
                    ReplicaRole::Trace // replicarole
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LoadReportingRemoveLoad,
                    ReconfigurationAgentProxyId,
                    size_t, 
                    Common::Guid // fuid
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageSenderOpen,
                    ReconfigurationAgentProxyId
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageSenderClose,
                    ReconfigurationAgentProxyId,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageSenderSetTimer,
                    ReconfigurationAgentProxyId,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageSenderUpdateTimer,
                    ReconfigurationAgentProxyId,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageSenderCallback,
                    ReconfigurationAgentProxyId,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageSenderAdd,
                    ReconfigurationAgentProxyId,
                    size_t
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageSenderSend,
                    ReconfigurationAgentProxyId,
                    std::wstring  // action
                    );

                DECLARE_RAP_STRUCTURED_TRACE(MessageSenderRemove,
                    ReconfigurationAgentProxyId,
                    std::wstring  // action
                    );

                DECLARE_RAP_STRUCTURED_TRACE(LFUPMTimerChange,
                    Common::StringLiteral, // tag
                    Reliability::ReconfigurationAgentComponent::LocalFailoverUnitProxyMap 
                    );

                DECLARE_RAP_STRUCTURED_TRACE(FailoverUnitProxyEndpointUpdate,
                    Common::Guid, // fuid
                    ReconfigurationAgentProxyId,
                    Common::ApiMonitoring::InterfaceName::Trace, // tag
                    std::wstring // value
                    );

                DECLARE_RAP_STRUCTURED_TRACE(ApiReportFault,
                    Common::Guid, // fuid
                    std::wstring, // node id
                    int64, // replica id
                    int64, // replica instance
                    FaultType::Trace,
                    Common::ActivityDescription);

                DECLARE_RAP_STRUCTURED_TRACE(LoadReportingUndefinedMetric,
                        std::wstring, // metric name
                        Common::Guid // fuid
                        );

                RAPEventSource();

                static Common::Global<RAPEventSource> Events;
        };
    }
}
