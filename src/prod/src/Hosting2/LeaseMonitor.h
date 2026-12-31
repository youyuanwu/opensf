// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <atomic>

namespace Transport
{
    class IpcClient;
};

namespace Hosting2
{
    class LeaseMonitor
        : Common::RootedObject
        , Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
        DENY_COPY(LeaseMonitor);
    public:
        LeaseMonitor(
            Common::ComponentRoot & root,
            std::wstring const & traceId,
            Transport::IpcClient & ipcClient,
            HANDLE leaseHandle,
            std::int64_t initialLeaseExpirationInTicks,
            Common::TimeSpan const leaseDuration,
            bool useDirectLease);

        bool IsLeaseExpired();

        void Close();

        static void DisableIpcLeasePolling();

    private:
        Common::TimeSpan GetPollInterval() const;
        Common::TimeSpan GetPollDelay(Common::TimeSpan pollInterval) const;
        void SetPollTimer(Common::TimeSpan leaseTtl, bool isForceSet);
        void PollLeaseExpiration();
        void OnLeaseRequestComplete(Common::AsyncOperationSPtr const & operation, Common::StopwatchTime requestTime);
        bool IsLeaseExpired_DirectRead();
        bool TryExtendExpiration(std::int64_t newExpiration, std::int64_t & storedExpiration);

        const std::wstring traceId_;
        const HANDLE leaseHandle_;
        Transport::IpcClient & ipcClient_;
        std::atomic<std::int64_t> expirationInTicks_;
        Common::TimerSPtr pollTimer_;
        bool useDirectLease_;
        const double minLeaseRenewInterval = 1000;
    };
}
