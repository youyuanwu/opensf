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
        class EventSource
        {
        public:
            Common::TraceEventWriter<std::wstring, Federation::NodeId, std::uint64_t> Activated;
            Common::TraceEventWriter<std::wstring, Federation::NodeId, std::uint64_t> Deactivated;
            Common::TraceEventWriter<std::wstring, Federation::NodeId, std::uint64_t, Common::TimeSpan> Ready;
            Common::TraceEventWriter<std::string, std::int32_t, std::int32_t, std::int32_t> Nodes;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::int64_t, std::int64_t, std::wstring, std::wstring, std::wstring, std::wstring> Movement;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::int64_t, std::int64_t, std::wstring, std::wstring, std::wstring> SwapPrimary;
            Common::TraceEventWriter<std::wstring, std::wstring, std::int64_t, std::int64_t, std::wstring, Federation::NodeId, std::wstring> Drop;
            Common::TraceEventWriter<std::uint16_t, std::wstring, Federation::NodeInstance, std::int64_t, std::int64_t, std::uint64_t, ServiceModel::ServicePackageVersionInstance, Common::DateTime, Common::DateTime> FMReplica;
            Common::TraceEventWriter<std::uint16_t, std::wstring, int, int, FailoverUnitDescription, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, bool, Common::DateTime, std::vector<Replica>> FMFailoverUnit;
            Common::TraceEventWriter<std::uint16_t, std::wstring> StateMachineAction;
            Common::TraceEventWriter<QueueCounts> QueueCounts;
            
            Common::TraceEventWriter<std::uint64_t> ClusterInPauseState;
            Common::TraceEventWriter<std::uint64_t> ClusterEndPauseState;
            Common::TraceEventWriter<Common::Guid, Federation::NodeInstance, std::int64_t, std::int64_t, Common::StringLiteral, std::wstring, std::wstring> EndpointsUpdated;

            Common::TraceEventWriter<std::wstring, PeriodicTaskName::Trace> PeriodicTaskBegin;
            Common::TraceEventWriter<std::wstring, PeriodicTaskName::Trace> PeriodicTaskBeginNoise;
            Common::TraceEventWriter<std::wstring, bool, std::uint64_t, int, std::int64_t> FTPeriodicTaskEnd;
            Common::TraceEventWriter<bool, bool, int> BackgroundEnumerationAborted;
            Common::TraceEventWriter<> BackgroundThreadStart;
            Common::TraceEventWriter<int, size_t, int, int, bool, bool> BackgroundThreadEndStatistics;
            Common::TraceEventWriter<int, size_t, int, bool> BackgroundThreadIterationEnd;
            Common::TraceEventWriter<std::wstring, bool> BackgroundThreadContextCompleted;

            Common::TraceEventWriter<FailoverUnitCountsContext::TraceWriter, bool> FailoverUnitCounts;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::int64_t, std::int64_t, std::wstring, Federation::NodeId> PromoteSecondary;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::int64_t, std::int64_t, std::wstring, Federation::NodeId> VoidMovement;
            Common::TraceEventWriter<PlbApiCallName::Trace, std::int64_t> PlbFunctionCallSlow;
            Common::TraceEventWriter<ServiceModel::ApplicationIdentifier, std::wstring, std::int64_t> CreateApplicationSuccess;
            Common::TraceEventWriter<std::wstring, ServiceModel::ApplicationIdentifier, std::int64_t, std::int64_t> AppRemoved;

            Common::TraceEventWriter<std::wstring, std::wstring, bool, size_t, size_t, size_t, size_t, size_t, size_t, bool> AppUpgradeInProgress;
            Common::TraceEventWriter<std::wstring, bool, size_t, size_t, size_t, size_t, size_t, size_t, bool> FabricUpgradeInProgress;

            Common::TraceEventWriter<QueueName::Trace, size_t> OnQueueFull;

            Common::TraceEventWriter<Common::Guid, std::wstring> OnQueueTimeout;

            Common::TraceEventWriter<ServiceModel::ApplicationIdentifier> PLBSafetyCheckForApplicationReceived;
            Common::TraceEventWriter<ServiceModel::ApplicationIdentifier, Common::ErrorCode>PLBSafetyCheckForApplicationProcessed;


            Common::TraceEventWriter<std::wstring, Common::TimeSpan, NodePeriodicTaskCounts> NodePeriodicTaskEnd;
            Common::TraceEventWriter<std::wstring, Common::TimeSpan, ServicePeriodicTaskCounts> ServicePeriodicTaskEnd;
            Common::TraceEventWriter<std::wstring, Common::TimeSpan, size_t, size_t> CreateContextsPeriodicTaskEnd;
            Common::TraceEventWriter<std::wstring, Common::TimeSpan, ServiceContextCounts> ServiceContextsPeriodicTaskEnd;
            Common::TraceEventWriter<std::wstring, Common::TimeSpan, bool> FailoverUnitContextsPeriodicTaskEnd;

            Common::TraceEventWriter<Common::Guid, size_t> Movements;

            EventSource(Common::TraceTaskCodes::Enum id);
        };
    }
}
