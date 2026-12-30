// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "VersionManager.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::LoggingReplicator;
using namespace TxnReplicator;
using namespace Data::Utilities;

VersionManager::VersionManager()
    : IInternalVersionManager()
    , KObject()
    , KShared()
    , versionListLock_()
    , lastDispatchingBarrier_(nullptr)
{
    NotificationKeyComparer::SPtr comparerSPtr(nullptr);
    ktl::StatusCode status = NotificationKeyComparer::Create(GetThisAllocator(), comparerSPtr);
    if (ktl::status::succeeded(status) == false)
    {
        SetConstructorStatus(status);
        return;
    }
    
    std::uint32_t consistencyLevel = ConcurrentDictionary<NotificationKey::SPtr, std::uint8_t>::DefaultConcurrencyLevel;
    std::uint32_t intialCapacity = ConcurrentDictionary<NotificationKey::SPtr, std::uint8_t>::DefaultInitialCapacity;
    status = ConcurrentDictionary<NotificationKey::SPtr, std::uint8_t>::Create(
        consistencyLevel, 
        intialCapacity, 
        NotificationKey::GetHashCode, 
        comparerSPtr.RawPtr(),
        GetThisAllocator(), 
        registeredNotifications_);
    if (ktl::status::succeeded(status) == false)
    {
        SetConstructorStatus(status);
        return;
    }

    SetConstructorStatus(status);
}

VersionManager::~VersionManager()
{
}

VersionManager::SPtr VersionManager::Create(/* [in] */ KAllocator & allocator)
{
    VersionManager * pointer = _new(VERSION_MANAGER_TAG, allocator) VersionManager();
   
    THROW_ON_ALLOCATION_FAILURE(pointer);
    THROW_ON_FAILURE(pointer->Status())
    return SPtr(pointer);
}

void VersionManager::Initialize(/* [in] */ IVersionProvider & versionProvider)
{
    ktl::StatusCode status = versionProvider.GetWeakIfRef(versionProviderSPtr_);
    THROW_ON_FAILURE(status);
}

void VersionManager::Reuse()
{
    {
        std::lock_guard guard(versionListLock_);

        versions_.clear();
    }

    registeredNotifications_->Clear();
    lastDispatchingBarrier_.Put(nullptr);
}

void VersionManager::UpdateDispatchingBarrierTask(/* [in] */ CompletionTask & barrierTask)
{
    lastDispatchingBarrier_.Put(&barrierTask);
}

Awaitable<ktl::StatusCode> VersionManager::TryRemoveCheckpointAsync(
    /* [in] */ std::int64_t checkpointLSNToBeRemoved,
    /* [in] */ std::int64_t nextCheckpointLSN) noexcept
{
    KShared$ApiEntry();

    ASSERT_IFNOT(
        nextCheckpointLSN > (checkpointLSNToBeRemoved + 1), 
        "Checkpoint is preceded by Barrier Record. Hence numbers should at least differ by 2. NextCheckpointLSN: {0} CheckpointLSNToBeRemoved: {1}", 
        checkpointLSNToBeRemoved, 
        nextCheckpointLSN);

    std::vector<Awaitable<std::int64_t>> taskList;

    {
        std::shared_lock guard(versionListLock_);

        auto first = FirstBlockingReader(checkpointLSNToBeRemoved, nextCheckpointLSN);
        if (first == versions_.end())
        {
            co_return STATUS_SUCCESS;
        }

        Versions::const_iterator last = versions_.upper_bound(nextCheckpointLSN);
        try { taskList.reserve(std::distance(first, last)); }
        catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }
        for (auto it = first; it != last; ++it)
        {
            taskList.push_back(it->second.removed->GetAwaitable());
        }
    }

    for (auto& task : taskList) { co_await task; }
    co_return STATUS_SUCCESS;
}

ktl::StatusCode VersionManager::TryRemoveVersion(
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ std::int64_t commitLSN,
    /* [in] */ std::int64_t nextCommitLSN,
    /* [out] */ TryRemoveVersionResult::SPtr & result) noexcept
{
    result = nullptr;

    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_SUCCESS;

    ASSERT_IFNOT(nextCommitLSN > commitLSN, "Next Commit LSN {0} > Commit LSN {1}", nextCommitLSN, commitLSN);

    TryRemoveVersionResult::Versions versionsKeepingItemAlive;
    TryRemoveVersionResult::Notifications notifications;

    {
        std::shared_lock guard(versionListLock_);

        auto first = FirstBlockingReader(commitLSN, nextCommitLSN);
        if (first == versions_.end())
        {
            return TryRemoveVersionResult::Create(true, GetThisAllocator(), result);
        }

        constexpr size_t defaultHashSetSize = 997;
        try { versionsKeepingItemAlive.reserve(defaultHashSetSize); }
        catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
        auto last = versions_.upper_bound(nextCommitLSN);
        for (auto it = first; it != last; ++it)
        {
            std::int64_t visibility = it->first;
            try { versionsKeepingItemAlive.insert(visibility); }
            catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
            NotificationKey::SPtr notificationKeySPtr;
            status = NotificationKey::Create(stateProviderId, visibility, GetThisAllocator(), notificationKeySPtr);

            RETURN_ON_FAILURE(status);

            bool isAdded = registeredNotifications_->TryAdd(notificationKeySPtr, UINT8_MAX);
            if (isAdded == false)
            {
                continue;
            }

            if (notifications.empty())
            {
                try { notifications.reserve(defaultHashSetSize); }
                catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
            }

            auto const& acs = it->second.removed;
            ProcessNotificationTask(*acs, *notificationKeySPtr);

            EnumerationCompletionResult::SPtr enumerationCompletionResult = nullptr;
            status = EnumerationCompletionResult::Create(visibility, *acs, GetThisAllocator(), enumerationCompletionResult);
            RETURN_ON_FAILURE(status);

            try { notifications.insert(std::move(enumerationCompletionResult)); }
            catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
        }
    }

    status = TryRemoveVersionResult::Create(
        false,
        std::move(versionsKeepingItemAlive),
        std::move(notifications),
        GetThisAllocator(),
        result);

    return status;
}

Awaitable<ktl::StatusCode> VersionManager::RegisterAsync(/* [out] */ FABRIC_SEQUENCE_NUMBER & vsn) noexcept
{
    KShared$ApiEntry();

    vsn = FABRIC_INVALID_SEQUENCE_NUMBER;
    ktl::StatusCode status = STATUS_SUCCESS;
    CompletionTask::SPtr snapLastDispatchingBarrier = lastDispatchingBarrier_.Get();

    if (snapLastDispatchingBarrier != nullptr)
    {
        co_await snapLastDispatchingBarrier->AwaitCompletion();
    }

    IVersionProvider::SPtr loggingReplicator = this->versionProviderSPtr_->TryGetTarget();
    ASSERT_IFNOT(loggingReplicator != nullptr, "LoggingReplicator could not have closed.");

    {
        std::lock_guard guard(versionListLock_);

        status = loggingReplicator->GetVersion(vsn);

        CO_RETURN_ON_FAILURE(status);

        ASSERT_IFNOT(
            versions_.empty() || vsn >= versions_.rbegin()->first,
            "Barriers must come in sorted order.");

        if (!versions_.empty() && versions_.rbegin()->first == vsn)
        {
            ++versions_.rbegin()->second.count;
        }
        else
        {
            AwaitableCompletionSource<std::int64_t>::SPtr acs;
            status = AwaitableCompletionSource<std::int64_t>::Create(GetThisAllocator(), VERSION_MANAGER_TAG, acs);

            CO_RETURN_ON_FAILURE(status);

            try { versions_.emplace_hint(versions_.end(), vsn, Readers{1, std::move(acs)}); }
            catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }
        }
    }

    co_return status;
}

ktl::StatusCode VersionManager::UnRegister(/* [in] */ FABRIC_SEQUENCE_NUMBER visibilityVersionNumber) noexcept
{
    AwaitableCompletionSource<std::int64_t>::SPtr notification = nullptr;

    {
        std::lock_guard guard(versionListLock_);

        auto it = versions_.find(visibilityVersionNumber);
        ASSERT_IFNOT(it != versions_.end(), "An item that is not registered cannot be unregistered");
        if (--it->second.count == 0)
        {
            notification = std::move(it->second.removed);
            versions_.erase(it);
        }
    }

    // Making sure that Tasks continuation runs outside the lock.
    if (notification != nullptr)
    {
        notification->SetResult(visibilityVersionNumber);
    }

    return STATUS_SUCCESS;
}

bool VersionManager::Test_VerifyState(
    /* [in] */ std::int32_t versionCount,
    /* [in] */ std::int32_t notificationCount,
    /* [in] */ std::int32_t registeredNotificationsCount)
{
    std::shared_lock guard(versionListLock_);
    size_t count = 0;
    for (auto const& [_, readers] : versions_) { count += readers.count; }
    return std::cmp_equal(count, versionCount) && std::cmp_equal(versions_.size(), notificationCount) &&
           std::cmp_equal(registeredNotifications_->Count, registeredNotificationsCount);
}

VersionManager::Versions::const_iterator VersionManager::FirstBlockingReader(std::int64_t version, std::int64_t nextVersion) const
{
    auto it = versions_.lower_bound(version);
    return it != versions_.end() && it->first < nextVersion ? it : versions_.end();
}

Task VersionManager::ProcessNotificationTask(
    /* [in] */ AwaitableCompletionSource<std::int64_t> & acs,
    /* [in] */ NotificationKey & key)
{
    KShared$ApiEntry();

    // Snap the inputs before we await the snapshot release since we need to keep them alive.
    NotificationKey::SPtr tmpKey(&key);
    AwaitableCompletionSource<std::int64_t>::SPtr tmpACS(&acs);

    co_await tmpACS->GetAwaitable();

    std::uint8_t outputByte;
    bool isRemoved = registeredNotifications_->TryRemove(tmpKey, outputByte);
    ASSERT_IFNOT(
        isRemoved,
        "Only one can register and only one can unregister. VSN: {0}",
        key.VisibilitySeqeuenceNumber);
    ASSERT_IFNOT(
        outputByte == UINT8_MAX,
        "Byte is always set to MaxValue. VSN: {0} Byte: {1}",
        key.VisibilitySeqeuenceNumber,
        outputByte);

    co_return;
}
