// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Reliability
{
    namespace FailoverManagerComponent
    {
        class EventSource
        {
        public:
            Common::TraceEventWriter<std::wstring, Federation::NodeId, uint64> Activated;
            Common::TraceEventWriter<std::wstring, Federation::NodeId, uint64> Deactivated;
            Common::TraceEventWriter<std::wstring, Federation::NodeId, uint64, Common::TimeSpan> Ready;
            Common::TraceEventWriter<std::string, int32, int32, int32> Nodes;
            Common::TraceEventWriter<Common::Guid, std::wstring, int64, int64, std::wstring, std::wstring, std::wstring, std::wstring> Movement;
            Common::TraceEventWriter<Common::Guid, std::wstring, int64, int64, std::wstring, std::wstring, std::wstring> SwapPrimary;
            Common::TraceEventWriter<std::wstring, std::wstring, int64, int64, std::wstring, Federation::NodeId, std::wstring> Drop;
            Common::TraceEventWriter<uint16, std::wstring, Federation::NodeInstance, int64, int64, uint64, ServiceModel::ServicePackageVersionInstance, Common::DateTime, Common::DateTime> FMReplica;
            Common::TraceEventWriter<uint16, std::wstring, int, int, FailoverUnitDescription, std::wstring, int64, int64, int64, int64, bool, Common::DateTime, std::vector<Replica>> FMFailoverUnit;
            Common::TraceEventWriter<uint16, std::wstring> StateMachineAction;
            Common::TraceEventWriter<QueueCounts> QueueCounts;
            
            Common::TraceEventWriter<uint64> ClusterInPauseState;
            Common::TraceEventWriter<uint64> ClusterEndPauseState;
            Common::TraceEventWriter<Common::Guid, Federation::NodeInstance, int64, int64, Common::StringLiteral, std::wstring, std::wstring> EndpointsUpdated;

            Common::TraceEventWriter<std::wstring, PeriodicTaskName::Trace> PeriodicTaskBegin;
            Common::TraceEventWriter<std::wstring, PeriodicTaskName::Trace> PeriodicTaskBeginNoise;
            Common::TraceEventWriter<std::wstring, bool, uint64, int, int64> FTPeriodicTaskEnd;
            Common::TraceEventWriter<bool, bool, int> BackgroundEnumerationAborted;
            Common::TraceEventWriter<> BackgroundThreadStart;
            Common::TraceEventWriter<int, size_t, int, int, bool, bool> BackgroundThreadEndStatistics;
            Common::TraceEventWriter<int, size_t, int, bool> BackgroundThreadIterationEnd;
            Common::TraceEventWriter<std::wstring, bool> BackgroundThreadContextCompleted;

            Common::TraceEventWriter<FailoverUnitCountsContext::TraceWriter, bool> FailoverUnitCounts;
            Common::TraceEventWriter<Common::Guid, std::wstring, int64, int64, std::wstring, Federation::NodeId> PromoteSecondary;
            Common::TraceEventWriter<Common::Guid, std::wstring, int64, int64, std::wstring, Federation::NodeId> VoidMovement;
            Common::TraceEventWriter<PlbApiCallName::Trace, int64> PlbFunctionCallSlow;
            Common::TraceEventWriter<ServiceModel::ApplicationIdentifier, std::wstring, int64> CreateApplicationSuccess;
            Common::TraceEventWriter<std::wstring, ServiceModel::ApplicationIdentifier, int64, int64> AppRemoved;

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
