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
        class ServiceEventSource
        {
        public:

            Common::TraceEventWriter<std::wstring, std::uint64_t, std::wstring> ServiceCreated;
            Common::TraceEventWriter<std::wstring, ServiceInfo, std::int64_t, std::int64_t> ServiceAdded;
            Common::TraceEventWriter<std::wstring> ServiceToBeDeleted;
            Common::TraceEventWriter<std::wstring, std::uint64_t> ServiceDeleted;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::wstring, std::wstring, std::wstring, std::uint64_t, bool, int, int, int, std::wstring, Common::Guid> ServiceCreatedOperational;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::wstring, std::wstring, std::wstring, std::uint64_t, bool, int, int, int, std::wstring> ServiceDeletedOperational;
            
            Common::TraceEventWriter<std::wstring, ServiceInfo, std::int64_t> ServiceRemoved;
            Common::TraceEventWriter<std::wstring, ServiceInfo, std::int64_t, std::int64_t> ServiceUpdate;
            Common::TraceEventWriter<std::wstring, ServiceDescription> CreateService_;
            Common::TraceEventWriter<std::wstring, ServiceDescription> CreateServiceDuringRebuild;
            Common::TraceEventWriter<std::wstring, ServiceDescription, size_t, size_t> UpdateService;
            Common::TraceEventWriter<std::wstring, Naming::ServiceUpdateDescription> UpdateSystemService;
            Common::TraceEventWriter<std::wstring, ServiceInfo> ServiceState;
            Common::TraceEventWriter<std::wstring, Common::ErrorCode, std::int64_t, std::int64_t> ServiceUpdateFailure;

            Common::TraceEventWriter<std::wstring, ServiceInfo, std::int64_t> UpdatedHealthSequence;
            Common::TraceEventWriter<std::wstring, ServiceInfo, Common::ErrorCode, std::int64_t> UpdateHealthSequenceFailed;
            Common::TraceEventWriter<std::wstring, ServiceModel::ApplicationIdentifier, Common::ErrorCode, std::int64_t, std::int64_t> AppUpdateFailure;
            
            Common::TraceEventWriter<ServiceCounts> ServiceCounts;

            Common::TraceEventWriter<ServiceTableUpdateMessageBody> LookupTableBroadcast;
            Common::TraceEventWriter<Common::VersionRangeCollection, Common::VersionRangeCollection> LookupTableBroadcastRanges;

            ServiceEventSource(Common::TraceTaskCodes::Enum id);

        };
    }
}
