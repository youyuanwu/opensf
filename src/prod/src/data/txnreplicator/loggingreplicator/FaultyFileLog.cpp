// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "data/logicallog/FileLogicalLog.h"
#include "data/utilities/UtilityBase.h"
import opensf.ktl.trace;
#ifdef PLATFORM_UNIX
namespace Data::Utilities { class PartitionedReplicaId; }
#else
#include "data/utilities/PartitionedReplicaId.h"
#include "FileLog.h"
#endif
#include "FaultyFileLog.h"

import std;

using namespace ktl;
using namespace Data::LoggingReplicator;
using namespace Data::Utilities;

FaultyFileLog::FaultyFileLog(/* [in] */ [[maybe_unused]] PartitionedReplicaId const & traceId)
#ifdef PLATFORM_UNIX
    : Data::Log::FileLogicalLog()
#else
    : FileLog(traceId)
#endif
{
    throwExceptionInAppendAsync_ = false;
    throwExceptionInFlushWithMarkerAsync_ = false;
    appendAsyncDelayInMs_ = 0;
    flushWithMarkerAsyncDelayInMs_ = 0;
    testExceptionStatusCode_ = STATUS_INSUFFICIENT_RESOURCES;
}

FaultyFileLog::~FaultyFileLog()
{
}

ktl::StatusCode FaultyFileLog::Create(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ KAllocator& allocator,
    /* [out] */ FaultyFileLog::SPtr& fileLogicalLog)
{
    ktl::StatusCode status;
    FaultyFileLog::SPtr context;

    context = _new(FAULTYFILELOGMANAGER_TAG, allocator) FaultyFileLog(traceId);
    if (!context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);
        return status;
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    fileLogicalLog = std::move(context);

    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> FaultyFileLog::AppendAsync(
    /* [in] */ KBuffer const& buffer,
    /* [in] */ std::int32_t offsetIntoBuffer,
    /* [in] */ std::uint32_t count,
    /* [in] */ CancellationToken const& cancellationToken
)
{
    if (appendAsyncDelayInMs_ > 0)
    {
        ktl::StatusCode status = co_await KTimer::StartTimerAsync(GetThisAllocator(), FAULTYFILELOGMANAGER_TAG, appendAsyncDelayInMs_, nullptr);
        THROW_ON_FAILURE(status);
    }

    if (throwExceptionInAppendAsync_)
    {
        co_return testExceptionStatusCode_;
    }
    else
    {
        ktl::StatusCode status = co_await __super::AppendAsync(buffer, offsetIntoBuffer, count, cancellationToken);
        co_return status;
    }
}

Awaitable<ktl::StatusCode> FaultyFileLog::FlushWithMarkerAsync(/* [in] */ CancellationToken const& cancellationToken)
{
    if (flushWithMarkerAsyncDelayInMs_ > 0)
    {
        ktl::StatusCode status = co_await KTimer::StartTimerAsync(GetThisAllocator(), FAULTYFILELOGMANAGER_TAG, flushWithMarkerAsyncDelayInMs_, nullptr);
        THROW_ON_FAILURE(status);
    }

    if (throwExceptionInFlushWithMarkerAsync_)
    {
        co_return testExceptionStatusCode_;
    }
    else
    {
        ktl::StatusCode status = co_await __super::FlushWithMarkerAsync(cancellationToken);
        co_return status;
    }
}
