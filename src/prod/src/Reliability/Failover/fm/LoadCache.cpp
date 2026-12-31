// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/RwLock.h"
#include "Common/TextTraceWriter.h"
#include "Common/Threadpool.h"
#include "Common/TraceEventWriter.h"
#include "Common/macro.h"
#include "TraceEnums.h"

import std;
import opensf.common.tracing;
import opensf.failover.fm.events;
import opensf.failover.fm.operations;

using namespace Common;
using namespace Store;
using namespace Reliability;
using namespace Reliability::FailoverManagerComponent;

StringLiteral const TraceLoadCache("LoadCache");

LoadCache::LoadCache(FailoverManager& fm, FailoverManagerStore& fmStore, LoadBalancingComponent::IPlacementAndLoadBalancing & plb, std::vector<LoadInfoSPtr> & loads)
    :   fm_(fm),
        fmStore_(fmStore),
        plb_(plb), 
        maxBatchSize_(static_cast<std::size_t>(FailoverConfig::GetConfig().MaxLoadUpdateBatchSize))
{
    for (std::size_t i = 0; i < loads.size(); i++)
    {
        loads_.insert(std::make_pair(FailoverUnitId(loads[i]->LoadDescription.FailoverUnitId), std::move(loads[i])));
    }

    for (int i = 0; i < FailoverConfig::GetConfig().MaxParallelLoadUpdates; i++)
    {
        activeLists_.push_back(std::make_unique<PersistenceList>());
    }
}

void LoadCache::GetAllFailoverUnitIds(std::vector<FailoverUnitId> & failoverUnitIds)
{
    AcquireReadLock grab(lock_);

    failoverUnitIds.reserve(loads_.size());
    for (auto it = loads_.begin(); it != loads_.end(); it++)
    {
        failoverUnitIds.push_back(it->first);
    }
}

void LoadCache::GetAllLoads(std::vector<LoadInfoSPtr> & loads)
{
    AcquireReadLock grab(lock_);

    for(auto it = loads_.begin(); it != loads_.end(); ++it)
    {
        loads.push_back(it->second);
    }
}

LoadInfoSPtr LoadCache::GetLoads(FailoverUnitId const& failoverUnitId) const
{
    AcquireReadLock grab(lock_);

    auto it = loads_.find(failoverUnitId);
    if (it != loads_.end())
    {
        return it->second;
    }

    return LoadInfoSPtr();
}

void LoadCache::UpdateLoads(LoadBalancingComponent::LoadOrMoveCostDescription && loads)
{
    AcquireExclusiveLock grab(lock_);

    FailoverUnitId failoverUnitId(loads.FailoverUnitId);

    auto it = loads_.find(failoverUnitId);
    if (it == loads_.end())
    {
        loads_.insert(std::make_pair(failoverUnitId, std::make_shared<LoadInfo>(std::move(loads))));
        Enqueue(failoverUnitId);
    }
    else if (it->second->MergeLoads(std::move(loads)))
    {
        Enqueue(failoverUnitId);
    }
}

void LoadCache::DeleteLoads(FailoverUnitId const& failoverUnitId)
{
    AcquireExclusiveLock grab(lock_);

    auto it = loads_.find(failoverUnitId);
    if (it != loads_.end() && it->second->MarkForDeletion())
    {
        Enqueue(failoverUnitId);
    }
}

void LoadCache::Enqueue(FailoverUnitId const & failoverUnitId)
{
    pendingQueue_.push(failoverUnitId);
}

void LoadCache::PeriodicPersist()
{
    AcquireExclusiveLock grab(lock_);

    fm_.Events.PeriodicTaskBeginNoise(fm_.Id, PeriodicTaskName::LoadCache);

    if (pendingQueue_.size() > 0)
    {
        fm_.WriteInfo(TraceLoadCache, "{0} load entries pending", pendingQueue_.size());
        StartPersist();
    }
}

void LoadCache::StartPersist()
{
    for (std::size_t i = 0; i < activeLists_.size() && pendingQueue_.size() > 0; i++)
    {
        if (activeLists_[i]->size() == 0)
        {
            ErrorCode result = PersistBatchAsync(i);
            if (!result.IsSuccess())
            {
                fm_.WriteWarning(TraceLoadCache, "Load report failed to persist: {0}", result);
                return;
            }
        }
    }
}

ErrorCode LoadCache::PersistBatchAsync(std::size_t listIndex)
{
    PersistenceListUPtr const & list = activeLists_[listIndex];
    IStoreBase::TransactionSPtr transactionSPtr;
    ErrorCode error = fmStore_.BeginTransaction(transactionSPtr);
    if (!error.IsSuccess())
    {
        return error;
    }

    while (pendingQueue_.size() > 0 && list->size() < maxBatchSize_)
    {
        FailoverUnitId id = pendingQueue_.front();
        list->push_back(id);
        pendingQueue_.pop();

        auto it = loads_.find(id);
        ASSERT_IF(it == loads_.end(),
            "Load for {0} not found", id);

        it->second->StartPersist();

        error = fmStore_.UpdateData(transactionSPtr, *(it->second));
        if (!error.IsSuccess())
        {
            OnPersistCompleted(listIndex, false, 0);

            transactionSPtr->Rollback();
            return error;
        }
    }

    transactionSPtr->BeginCommit(
        TimeSpan::MaxValue,
        [this, transactionSPtr, listIndex] (AsyncOperationSPtr const & contextSPtr) mutable
        {
            std::int64_t operationLSN = 0;
            ErrorCode result = transactionSPtr->EndCommit(contextSPtr, operationLSN);

            auto root = this->fm_.CreateComponentRoot();
            LoadCache* loadCache = this;
            std::size_t index = listIndex;
            Threadpool::Post([loadCache, index, operationLSN, result, root]
            {
                loadCache->PersistCallback(index, operationLSN, result);
            });
        },
        fm_.CreateAsyncOperationRoot());

    return error;
}

void LoadCache::PersistCallback(std::size_t listIndex, std::int64_t operationLSN, ErrorCode result)
{
    AcquireExclusiveLock grab(lock_);

    if (result.IsSuccess())
    {
        fm_.WriteInfo(TraceLoadCache, "{0} load entries persisted",
            activeLists_[listIndex]->size());
    }
    else
    {
        fm_.WriteWarning(TraceLoadCache, "Load report failed to persist: {0}",
            result);
    }

    OnPersistCompleted(listIndex, result.IsSuccess(), operationLSN);
}

void LoadCache::OnPersistCompleted(std::size_t listIndex, bool isSuccess, std::int64_t operationLSN)
{
    PersistenceListUPtr const & list = activeLists_[listIndex];
    for (auto id : *list)
    {
        auto it = loads_.find(id);
        ASSERT_IF(it == loads_.end(),
            "Load for {0} not found", id);

        auto peristenceState = it->second->PersistenceState;

        if (isSuccess)
        {
            it->second->PostCommit(operationLSN);
        }

        bool isDeleted = peristenceState == PersistenceState::ToBeDeleted;

        bool pendingUpdate = it->second->OnPersistCompleted(isSuccess, isDeleted, plb_);

        if (isDeleted)
        {
            loads_.erase(it);
        }
        else if (pendingUpdate)
        {
            pendingQueue_.push(id);
        }
    }

    list->clear();

    if (isSuccess && pendingQueue_.size() >= maxBatchSize_)
    {
        StartPersist();
    }
}

void LoadCache::WriteTo(TextWriter& writer, FormatOptions const&) const
{
    for (auto const& pair : loads_)
    {
        writer.Write(*pair.second);
    }
}

