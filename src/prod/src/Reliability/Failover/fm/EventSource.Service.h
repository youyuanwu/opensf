// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Reliability
{
    namespace FailoverManagerComponent
    {
        class ServiceEventSource
        {
        public:

            Common::TraceEventWriter<std::wstring, uint64, std::wstring> ServiceCreated;
            Common::TraceEventWriter<std::wstring, ServiceInfo, int64, int64> ServiceAdded;
            Common::TraceEventWriter<std::wstring> ServiceToBeDeleted;
            Common::TraceEventWriter<std::wstring, uint64> ServiceDeleted;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::wstring, std::wstring, std::wstring, uint64, bool, int, int, int, std::wstring, Common::Guid> ServiceCreatedOperational;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::wstring, std::wstring, std::wstring, uint64, bool, int, int, int, std::wstring> ServiceDeletedOperational;
            
            Common::TraceEventWriter<std::wstring, ServiceInfo, int64> ServiceRemoved;
            Common::TraceEventWriter<std::wstring, ServiceInfo, int64, int64> ServiceUpdate;
            Common::TraceEventWriter<std::wstring, ServiceDescription> CreateService_;
            Common::TraceEventWriter<std::wstring, ServiceDescription> CreateServiceDuringRebuild;
            Common::TraceEventWriter<std::wstring, ServiceDescription, size_t, size_t> UpdateService;
            Common::TraceEventWriter<std::wstring, Naming::ServiceUpdateDescription> UpdateSystemService;
            Common::TraceEventWriter<std::wstring, ServiceInfo> ServiceState;
            Common::TraceEventWriter<std::wstring, Common::ErrorCode, int64, int64> ServiceUpdateFailure;

            Common::TraceEventWriter<std::wstring, ServiceInfo, int64> UpdatedHealthSequence;
            Common::TraceEventWriter<std::wstring, ServiceInfo, Common::ErrorCode, int64> UpdateHealthSequenceFailed;
            Common::TraceEventWriter<std::wstring, ServiceModel::ApplicationIdentifier, Common::ErrorCode, int64, int64> AppUpdateFailure;
            
            Common::TraceEventWriter<ServiceCounts> ServiceCounts;

            Common::TraceEventWriter<ServiceTableUpdateMessageBody> LookupTableBroadcast;
            Common::TraceEventWriter<Common::VersionRangeCollection, Common::VersionRangeCollection> LookupTableBroadcastRanges;

            ServiceEventSource(Common::TraceTaskCodes::Enum id);

        };
    }
}
