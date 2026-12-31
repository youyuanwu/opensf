// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StringUtility.h"
#include "Common/AsyncOperation.h"
#include "Common/ErrorCode.h"
#include "Common/RwLock.h"
#include "Hosting2/OperationStatus.h"
#include "Hosting2/PendingOperationMap.h"

import std;

using namespace Common;
using namespace Hosting2;

// ********************************************************************************************************************
// PendingOperationMap::PendingOperation implementation
//
struct PendingOperationMap::PendingOperation
{
     DENY_COPY(PendingOperation)

public:
    PendingOperation(std::wstring const & operationId)
        : Status(operationId),
        Operation()
    {
    }

public:
    OperationStatus Status;
    AsyncOperationSPtr Operation;
    std::uint64_t InstanceId;
};

// ********************************************************************************************************************
// PendingOperationMap implementation
//
PendingOperationMap::PendingOperationMap()
    : map_(),
    lock_(),
    isClosed_(false)
{
}

PendingOperationMap::~PendingOperationMap()
{
}

ErrorCode PendingOperationMap::Get(
    std::wstring const & operationId,
    /* [out] */ std::uint64_t & instanceId,
    /* [out] */ Common::AsyncOperationSPtr & operation,
    /* [out] */ OperationStatus & status) const
{
    {
        AcquireReadLock lock(lock_);
        if (isClosed_) { return ErrorCode(ErrorCodeValue::ObjectClosed); }

        auto iter = map_.find(operationId);
        if (iter == map_.end())
        {
            return ErrorCode(ErrorCodeValue::NotFound);
        }
        else
        {
            status = iter->second->Status;
            operation = iter->second->Operation;
            instanceId = iter->second->InstanceId;

            return ErrorCode(ErrorCodeValue::Success);
        }
    }
}

ErrorCode PendingOperationMap::GetStatus(
    std::wstring const & operationId,
    /* [out] */ OperationStatus & status) const
{
    {
        AcquireReadLock lock(lock_);
        if (isClosed_) { return ErrorCode(ErrorCodeValue::ObjectClosed); }

        auto iter = map_.find(operationId);
        if (iter == map_.end())
        {
            return ErrorCode(ErrorCodeValue::NotFound);
        }
        else
        {
            status = iter->second->Status;
            return ErrorCode(ErrorCodeValue::Success);
        }
    }
}

ErrorCode PendingOperationMap::GetPendingAsyncOperations(/* [out] */ std::vector<AsyncOperationSPtr> & pendingAyncOperations) const
{
    {
        AcquireReadLock lock(lock_);
        if (isClosed_) { return ErrorCode(ErrorCodeValue::ObjectClosed); }

        for(auto iter = map_.begin(); iter != map_.end(); ++iter)
        {
            if(iter->second->Operation)
            {
                pendingAyncOperations.push_back(iter->second->Operation);
            }
        }
    }

    return ErrorCodeValue::Success;
}

ErrorCode PendingOperationMap::Start(
    std::wstring const & operationId,
    std::uint64_t instanceId,
    AsyncOperationSPtr const & operation,
    /* [out] */ OperationStatus & status)
{
    return this->Start(operationId, instanceId, operation, nullptr, status);
}

ErrorCode PendingOperationMap::Start(
    std::wstring const & operationId,
    std::uint64_t instanceId,
    AsyncOperationSPtr const & operation,
    ShouldReplaceCallback const & shouldReplaceCallback,
    /* [out] */ OperationStatus & status)
{
    AsyncOperationSPtr cancelOperation = nullptr;

    {
        AcquireWriteLock lock(lock_);
        if (isClosed_) { return ErrorCode(ErrorCodeValue::ObjectClosed); }

        auto iter = map_.find(operationId);
        if (iter != map_.end())
        {
            if ((shouldReplaceCallback != 0) && (shouldReplaceCallback(iter->second->Operation, iter->second->InstanceId, iter->second->Status)))
            {
                cancelOperation = iter->second->Operation;
                map_.erase(iter);
            }
            else
            {
                status = iter->second->Status;
                return ErrorCode(ErrorCodeValue::AlreadyExists);
            }
        }

        {
            auto pendingOperation = std::make_shared<PendingOperation>(operationId);
            pendingOperation->Status.State = OperationState::InProgress;
            pendingOperation->Operation = operation;
            pendingOperation->InstanceId = instanceId;

            status = pendingOperation->Status;
            map_.insert(std::make_pair(operationId, std::move(pendingOperation)));
        }
    }

    if (cancelOperation != nullptr)
    {
        cancelOperation->Cancel();
    }

    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode PendingOperationMap::UpdateStatus(std::wstring const & operationId, std::uint64_t instanceId, OperationStatus const status)
{
    {
        AcquireWriteLock lock(lock_);
        if (isClosed_) { return ErrorCode(ErrorCodeValue::ObjectClosed); }

        auto iter = map_.find(operationId);
        if ((iter == map_.end()) || (iter->second->InstanceId != instanceId))
        {
            return ErrorCode(ErrorCodeValue::NotFound);
        }
        else
        {
            if(iter->second->Status.State != OperationState::Completed)
	        {
                iter->second->Status = status;
                return ErrorCode(ErrorCodeValue::Success);
            }
            else
            {
                return ErrorCode(ErrorCodeValue::InvalidState);
            }
        }
    }
}

ErrorCode PendingOperationMap::Complete(std::wstring const & operationId, std::uint64_t instanceId, OperationStatus const status)
{
    {
        AcquireWriteLock lock(lock_);
        if (isClosed_) { return ErrorCode(ErrorCodeValue::ObjectClosed); }

        auto iter = map_.find(operationId);
        if ((iter == map_.end()) || (iter->second->InstanceId != instanceId))
        {
            return ErrorCode(ErrorCodeValue::NotFound);
        }
        else
        {
            iter->second->Status = status;
            iter->second->Operation.reset();
            return ErrorCode(ErrorCodeValue::Success);
        }
    }
}

void PendingOperationMap::Remove(std::wstring const & operationId, std::uint64_t instanceId)
{
    {
        AcquireWriteLock lock(lock_);
        if (isClosed_) { return; }

        auto iter = map_.find(operationId);
        if ((iter != map_.end()) && (iter->second->InstanceId == instanceId))
        {
            map_.erase(iter);
        }
    }
}

std::vector<AsyncOperationSPtr> PendingOperationMap::Close()
{
    std::vector<AsyncOperationSPtr> removed;
    {
        AcquireWriteLock lock(lock_);
        if (!isClosed_)
        {
            for(auto iter = map_.begin(); iter != map_.end(); ++iter)
            {
                if (iter->second->Operation)
                {
                    removed.push_back(iter->second->Operation);
                }
            }
            map_.clear();
            isClosed_ = true;
        }
    }

    return removed;
}

bool PendingOperationMap::IsEmpty() const
{
    AcquireWriteLock lock(lock_);
    return map_.empty();
}
