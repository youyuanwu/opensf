// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LeaseAgent/LeaseAgent.h"
#include "LeaseAgent/LeaseDriverError.h"
#include "Common/ByteBuffer.h"
#include "Common/AsyncFile.h"
#include "Common/ComponentConfig.h"
#include "Common/FabricEnvironment.h"
#include "Common/Path.h"
#include "Common/Random.h"
#include "Common/Stopwatch.h"
#include "ServiceModel/federation/NodeId.h"
#include "Federation/FederationConfig.h"
#include "Lease/inc/public/leaselayerpublic.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace LeaseWrapper;

namespace
{
    StringLiteral const TraceHeartbeat("Heartbeat");

    // AsyncFile borrows the HANDLE by reference until the write completes.
    struct ProbeFile
    {
        DENY_COPY(ProbeFile);

        explicit ProbeFile(std::wstring const & path)
            : handle(::CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                FILE_FLAG_WRITE_THROUGH | FILE_FLAG_NO_BUFFERING | FILE_FLAG_OVERLAPPED, nullptr))
        {
        }

        ~ProbeFile()
        {
            if (handle != INVALID_HANDLE_VALUE && !::CloseHandle(handle))
                LeaseAgent::WriteWarning(TraceHeartbeat, "Cannot close disk probe file, error {0}", ::GetLastError());
        }

        HANDLE const handle;
    };

    struct DiskProbe
    {
        Random random;
        ByteBuffer buffer;
        std::shared_ptr<ProbeFile> cachedFile;
    };
}

void LeaseWrapper::SetLeaseDriverError(DWORD error) noexcept
{
    ::SetLastError(error);
}

void LeaseAgent::StopHeartbeat()
{
    if (heartbeatTimer_)
    {
        heartbeatTimer_->Cancel();
        heartbeatTimer_.reset();
    }
}

void LeaseAgent::TryStartHeartbeat()
{
    auto & config = Federation::FederationConfig::GetConfig();
    if (config.HeartbeatInterval == TimeSpan::Zero || heartbeatTimer_) return;

    std::wstring root;
    if (!FabricEnvironment::GetFabricDataRoot(root).IsSuccess()) root.clear();
    auto filename = root.empty() ? L"LeaseHeartbeat.tmp" : Path::Combine(root, L"LeaseHeartbeat.tmp");
    auto reopenFilename = root.empty() ? L"LeaseHeartbeatReopen.tmp" : Path::Combine(root, L"LeaseHeartbeatReopen.tmp");
    WriteInfo(TraceHeartbeat, "Disk probe {0}, filename = {1}, reopen filename = {2}", *this, filename, reopenFilename);

    heartbeatTimer_ = Timer::Create("Lease.Heartbeat",
        [this, pRoot = Root.shared_from_this(), probe = std::make_shared<DiskProbe>(), filename, reopenFilename]
        (TimerSPtr const & timer)
    {
        auto & settings = Federation::FederationConfig::GetConfig();
        int sectors = settings.DiskProbeBufferSectorCount;
        int sectorSize = settings.DiskSectorSize;
        if (sectors == (std::numeric_limits<int>::min)() || sectorSize < 0 ||
            static_cast<std::int64_t>(std::abs(sectors)) * sectorSize > MAXDWORD)
        {
            WriteWarning(TraceHeartbeat, "Invalid disk probe sector count {0} or size {1}", sectors, sectorSize);
            ::UpdateHeartbeatResult(ERROR_INVALID_PARAMETER);
            timer->Change(settings.HeartbeatInterval);
            return;
        }
        if (sectors < 0)
        {
            sectors = probe->random.Next(-sectors) + 1;
        }
        auto size = static_cast<std::size_t>(sectors) * sectorSize;
        if (size == 0)
        {
            ::UpdateHeartbeatResult(ERROR_SUCCESS);
            timer->Change(settings.HeartbeatInterval);
            return;
        }

        int data = settings.DiskProbeBufferData;
        if (data < 0)
        {
            probe->buffer.resize(size);
            probe->random.NextBytes(probe->buffer);
        }
        else
        {
            probe->buffer.assign(size, static_cast<BYTE>(data));
        }

        bool reopen = settings.DiskProbeReopenFile;
        auto file = reopen ? nullptr : probe->cachedFile;
        if (!file)
        {
            file = std::make_shared<ProbeFile>(reopen ? reopenFilename : filename);
            if (file->handle == INVALID_HANDLE_VALUE)
            {
                WriteWarning(TraceHeartbeat, "Disk probe {0}, cannot open disk probing file, error {1}", *this, ::GetLastError());
                timer->Change(settings.HeartbeatInterval);
                return;
            }
            if (!reopen) probe->cachedFile = file;
        }

        auto start = Stopwatch::Now();
        AsyncFile::BeginWriteFile(file->handle, probe->buffer, TimeSpan::MaxValue,
            [pRoot, timer, file, start](AsyncOperationSPtr const & operation)
        {
            DWORD winError;
            auto result = AsyncFile::EndWriteFile(operation, winError);
            WriteInfo(TraceHeartbeat, "Disk probe time = {0}, error code = {1}", Stopwatch::Now() - start, winError);
            if (result.IsWin32Error(ERROR_DISK_FULL) || result.IsWin32Error(ERROR_HANDLE_DISK_FULL))
                winError = ERROR_SUCCESS;
            ::UpdateHeartbeatResult(winError);
            timer->Change(Federation::FederationConfig::GetConfig().HeartbeatInterval);
        }, nullptr);
    }, false);

    heartbeatTimer_->SetCancelWait();
    heartbeatTimer_->Change(TimeSpan::Zero);
}
