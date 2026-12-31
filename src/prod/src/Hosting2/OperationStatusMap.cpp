// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StringUtility.h"
#include "Common/FormatHandler.h"
#include "Common/ErrorCode.h"
#include "Common/RwLock.h"
#include "Hosting2/OperationStatus.h"
#include "Hosting2/OperationStatusMap.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Hosting2;

OperationStatusMap::OperationStatusMap()
    : lock_()
{
}

void OperationStatusMap::Initialize(std::wstring const & id)
{
    {
        AcquireWriteLock lock(lock_);
        auto status = OperationStatus();
        status.State = OperationState::NotStarted;
        map_[id] = status;
    }
}

bool OperationStatusMap::TryInitialize(std::wstring const & id, /* [out] */ OperationStatus & initializedStatus)
{
    {
        AcquireWriteLock lock(lock_);
        auto iter = map_.find(id);
        if (iter == map_.end())
        {
            initializedStatus = OperationStatus();
            initializedStatus.State = OperationState::NotStarted;
            map_[id] = initializedStatus;
            return true;
        }
        else
        {
            initializedStatus = iter->second;
            return false;
        }
    }
}

OperationStatus OperationStatusMap::Get(std::wstring const & id) const
{
    {
        AcquireReadLock lock(lock_);
        auto iter = map_.find(id);
        if (iter != map_.end())
        {
            return iter->second;
        }
        else
        {
            return OperationStatus();
        }
    }
}

bool OperationStatusMap::TryGet(std::wstring const & id, /* [out] */ OperationStatus & status) const
{
    {
        AcquireReadLock lock(lock_);
        auto iter = map_.find(id);
        if (iter != map_.end())
        {
            status = iter->second;
            return true;
        }
        else
        {
            return false;
        }
    }
}

void OperationStatusMap::Set(std::wstring const & id, OperationStatus const status)
{
    {
        AcquireWriteLock lock(lock_);
        auto iter = map_.find(id);
        if (iter != map_.end())
        {
            iter->second = status;
        }
    }
}

void OperationStatusMap::Set(std::wstring const & id, ErrorCode const & error, OperationState::Enum const & state, std::uint32_t failureCount, std::uint32_t internalFailureCount)
{
    {
        AcquireWriteLock lock(lock_);
        auto iter = map_.find(id);
        if (iter != map_.end())
        {
            iter->second.State = state;
            iter->second.LastError = error;
            iter->second.FailureCount = failureCount;
            iter->second.InternalFailureCount = internalFailureCount;
        }
    }
}

void OperationStatusMap::SetState(std::wstring const & id, OperationState::Enum const & state)
{
    {
        AcquireWriteLock lock(lock_);
        auto iter = map_.find(id);
        if (iter != map_.end())
        {
            iter->second.State = state;
        }
    }
}

void OperationStatusMap::SetFailureCount(std::wstring const & id, std::uint32_t failureCount)
{
    {
        AcquireWriteLock lock(lock_);
        auto iter = map_.find(id);
        if (iter != map_.end())
        {
            iter->second.FailureCount = failureCount;
        }
    }
}

void OperationStatusMap::SetError(std::wstring const & id, ErrorCode const & error)
{
    {
        AcquireWriteLock lock(lock_);
        auto iter = map_.find(id);
        if (iter != map_.end())
        {
            iter->second.LastError = error;
        }
    }
}

bool OperationStatusMap::TryRemove(std::wstring const & id, /* [out] */ OperationStatus & status)
{
    {
        AcquireWriteLock lock(lock_);
        auto iter = map_.find(id);
        if (iter != map_.end())
        {
            status = iter->second;
            map_.erase(iter);
            return true;
        }
        else
        {
            status = OperationStatus();
            return false;
        }
    }
}

std::string OperationStatusMap::AddField(TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "OperationStatusMap: {0}";
    std::size_t index = 0;
    traceEvent.AddEventField<std::wstring>(format, name + ".info1", index);
    return format;
}

void OperationStatusMap::FillEventData(TraceEventContext & context) const
{
    context.WriteCopy<std::wstring>(wformatString(*this));
}

void OperationStatusMap::WriteTo(/* [in] */ TextWriter & w, FormatOptions const &) const
{
    {
        AcquireReadLock lock(lock_);
        for(auto iter = map_.begin(); iter != map_.end(); ++iter)
        {
            w.Write("Id={0}, Status={1}", iter->first, iter->second);
        }
    }
}
