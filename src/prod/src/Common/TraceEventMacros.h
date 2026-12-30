// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define DECLARE_STRUCTURED_TRACE(traceName, ...) Common::TraceEventWriter<__VA_ARGS__> traceName;

#define DECLARE_OPERATIONAL_TRACE(traceName, ...) \
    DECLARE_STRUCTURED_TRACE(traceName, Common::Guid, __VA_ARGS__)

#define DECLARE_CLUSTER_OPERATIONAL_TRACE(traceName, ...) \
    DECLARE_OPERATIONAL_TRACE(traceName, __VA_ARGS__)

#define DECLARE_NODES_OPERATIONAL_TRACE(traceName, ...) \
    DECLARE_OPERATIONAL_TRACE(traceName, std::wstring, __VA_ARGS__)

#define DECLARE_APPLICATIONS_OPERATIONAL_TRACE(traceName, ...) \
    DECLARE_OPERATIONAL_TRACE(traceName, std::wstring, __VA_ARGS__)

#define DECLARE_SERVICES_OPERATIONAL_TRACE(traceName, ...) \
    DECLARE_OPERATIONAL_TRACE(traceName, std::wstring, __VA_ARGS__)

#define DECLARE_PARTITIONS_OPERATIONAL_TRACE(traceName, ...) \
    DECLARE_OPERATIONAL_TRACE(traceName, Common::Guid, __VA_ARGS__)

#define DECLARE_REPLICAS_OPERATIONAL_TRACE(traceName, ...) \
    DECLARE_OPERATIONAL_TRACE(traceName, Common::Guid, FABRIC_REPLICA_ID, __VA_ARGS__)

#define BEGIN_STRUCTURED_TRACES( Component ) \
    public: \
    Component() : \

#define END_STRUCTURED_TRACES \
    dummyMember() \
    { } \
    bool dummyMember; \

#define STRUCTURED_TRACE(traceName, taskCode, traceId, traceLevel, ...) \
    traceName(Common::TraceTaskCodes::taskCode, traceId, #traceName, Common::LogLevel::traceLevel, __VA_ARGS__)

#define STRUCTURED_COMPLETE_TRACE(traceName, taskCode, traceId, traceLevel, traceChannelType, traceKeywords, ...) \
	traceName(Common::TraceTaskCodes::taskCode, traceId, #traceName, Common::LogLevel::traceLevel, Common::TraceChannelType::traceChannelType, Common::TraceKeywords::traceKeywords, __VA_ARGS__)

#define STRUCTURED_DEL_QUERY_TRACE(tableName, traceName, taskCode, traceId, traceLevel, ...) \
    STRUCTURED_QUERY_TRACE(tableName##_DEL, traceName, taskCode, traceId, traceLevel, __VA_ARGS__)

#define STRUCTURED_QUERY_TRACE(tableName, traceName, taskCode, traceId, traceLevel, ...) \
    STRUCTURED_QUERY_TRACE_HELPER(traceName, _##tableName##_##traceName, taskCode, traceId, traceLevel, __VA_ARGS__)

    // Note: To be removed after all operational traces is changed to use the new macros.
#define STRUCTURED_OPERATIONAL_TRACE(tablePrefix, traceName, taskCode, traceId, traceLevel, ...) \
    STRUCTURED_QUERY_TRACE_HELPER(traceName, _##tablePrefix##Ops_##traceName, taskCode, traceId, traceLevel, Common::TraceChannelType::Operational, __VA_ARGS__)

#define OPERATIONAL_TRACE(traceName, tablePrefix, publicEventName, category, taskCode, traceId, traceLevel, formatString, ...) \
    STRUCTURED_OPERATIONAL_TRACE_HELPER(traceName, _##tablePrefix##Ops_##traceName, publicEventName, category, taskCode, traceId, traceLevel, Common::TraceChannelType::Operational, formatString, "eventInstanceId", __VA_ARGS__)

#define CLUSTER_OPERATIONAL_TRACE(traceName, publicEventName, category, taskCode, traceId, traceLevel, formatString, ...) \
    OPERATIONAL_TRACE(traceName, Cluster, publicEventName, category, taskCode, traceId, traceLevel, formatString, __VA_ARGS__)

#define NODES_OPERATIONAL_TRACE(traceName, publicEventName, category, taskCode, traceId, traceLevel, formatString, ...) \
    OPERATIONAL_TRACE(traceName, Nodes, publicEventName, category, taskCode, traceId, traceLevel, formatString, "nodeName", __VA_ARGS__)

#define APPLICATIONS_OPERATIONAL_TRACE(traceName, publicEventName, category, taskCode, traceId, traceLevel, formatString, ...) \
    OPERATIONAL_TRACE(traceName, Applications, publicEventName, category, taskCode, traceId, traceLevel, formatString, "applicationName", __VA_ARGS__)

#define SERVICES_OPERATIONAL_TRACE(traceName, publicEventName, category, taskCode, traceId, traceLevel, formatString, ...) \
    OPERATIONAL_TRACE(traceName, Services, publicEventName, category, taskCode, traceId, traceLevel, formatString, "serviceName", __VA_ARGS__)

#define PARTITIONS_OPERATIONAL_TRACE(traceName, publicEventName, category, taskCode, traceId, traceLevel, formatString, ...) \
    OPERATIONAL_TRACE(traceName, Partitions, publicEventName, category, taskCode, traceId, traceLevel, formatString, "partitionId", __VA_ARGS__)

#define REPLICAS_OPERATIONAL_TRACE(traceName, publicEventName, category, taskCode, traceId, traceLevel, formatString, ...) \
    OPERATIONAL_TRACE(traceName, Replicas, publicEventName, category, taskCode, traceId, traceLevel, formatString, "partitionId", "replicaId", __VA_ARGS__)

#define STRUCTURED_QUERY_TRACE_HELPER(traceName, queryTraceName, taskCode, traceId, traceLevel, ...) \
    traceName(Common::TraceTaskCodes::taskCode, traceId, #queryTraceName, Common::LogLevel::traceLevel, __VA_ARGS__)

#define STRUCTURED_OPERATIONAL_TRACE_HELPER(traceName, queryTraceName, publicEventName, category, taskCode, traceId, traceLevel, ...) \
    traceName(ExtendedEventMetadata::Create(publicEventName, category), Common::TraceTaskCodes::taskCode, traceId, #queryTraceName, Common::LogLevel::traceLevel, __VA_ARGS__)

#define OperationalStateTransitionCategory L"StateTransition"
#define OperationalLifeCycleCategory L"LifeCycle"
#define OperationalUpgradeCategory L"Upgrade"
#define OperationalHealthCategory L"Health"
