// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LogTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::LoggingReplicator;
using namespace TxnReplicator;
using namespace Data::Utilities;

inline ULONG Hash(__in EnumerationCompletionResult::SPtr const & enumerationCompletionResult)
{
    return enumerationCompletionResult->GetHashCode();
}

inline BOOLEAN Equals(__in EnumerationCompletionResult::SPtr const & one, __in EnumerationCompletionResult::SPtr const & two)
{
    if (one == nullptr && two == nullptr)
    {
        return TRUE;
    }

    if ((one == nullptr && two != nullptr) || (one != nullptr && two == nullptr))
    {
        return FALSE;
    }

    return *one == *two;
}

VersionManager::VersionManager()
    : IInternalVersionManager()
    , KObject()
    , KShared()
    , versionListLock_()
    , lastDispatchingBarrier_(nullptr)
{
    NotificationKeyComparer::SPtr comparerSPtr(nullptr);
    NTSTATUS status = NotificationKeyComparer::Create(GetThisAllocator(), comparerSPtr);
    if (NT_SUCCESS(status) == false)
    {
        SetConstructorStatus(status);
        return;
    }
    
    ULONG consistencyLevel = ConcurrentDictionary<NotificationKey::SPtr, byte>::DefaultConcurrencyLevel;
    ULONG intialCapacity = ConcurrentDictionary<NotificationKey::SPtr, byte>::DefaultInitialCapacity;
    status = ConcurrentDictionary<NotificationKey::SPtr, byte>::Create(
        consistencyLevel, 
        intialCapacity, 
        NotificationKey::GetHashCode, 
        comparerSPtr.RawPtr(),
        GetThisAllocator(), 
        registeredNotifications_);
    if (NT_SUCCESS(status) == false)
    {
        SetConstructorStatus(status);
        return;
    }

    SetConstructorStatus(status);
}

VersionManager::~VersionManager()
{
}

VersionManager::SPtr VersionManager::Create(__in KAllocator & allocator)
{
    VersionManager * pointer = _new(VERSION_MANAGER_TAG, allocator) VersionManager();
   
    THROW_ON_ALLOCATION_FAILURE(pointer);
    THROW_ON_FAILURE(pointer->Status())
    return SPtr(pointer);
}

void VersionManager::Initialize(__in IVersionProvider & versionProvider)
{
    NTSTATUS status = versionProvider.GetWeakIfRef(versionProviderSPtr_);
    THROW_ON_FAILURE(status);
}

void VersionManager::Reuse()
{
    versionListLock_.AcquireExclusive();
    {
        KFinally([&] {versionListLock_.ReleaseExclusive(); });

        versions_.clear();
    }

    registeredNotifications_->Clear();
    lastDispatchingBarrier_.Put(nullptr);
}

void VersionManager::UpdateDispatchingBarrierTask(__in CompletionTask & barrierTask)
{
    lastDispatchingBarrier_.Put(&barrierTask);
}

Awaitable<NTSTATUS> VersionManager::TryRemoveCheckpointAsync(
    __in LONG64 checkpointLSNToBeRemoved,
    __in LONG64 nextCheckpointLSN) noexcept
{
    KShared$ApiEntry();

    ASSERT_IFNOT(
        nextCheckpointLSN > (checkpointLSNToBeRemoved + 1), 
        "Checkpoint is preceded by Barrier Record. Hence numbers should at least differ by 2. NextCheckpointLSN: {0} CheckpointLSNToBeRemoved: {1}", 
        checkpointLSNToBeRemoved, 
        nextCheckpointLSN);

    std::vector<Awaitable<LONG64>> taskList;

    versionListLock_.AcquireShared();
    {
        KFinally([&] {versionListLock_.ReleaseShared(); });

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

NTSTATUS VersionManager::TryRemoveVersion(
    __in LONG64 stateProviderId,
    __in LONG64 commitLSN,
    __in LONG64 nextCommitLSN,
    __out TryRemoveVersionResult::SPtr & result) noexcept
{
    result = nullptr;

    KShared$ApiEntry();

    NTSTATUS status = STATUS_SUCCESS;

    ASSERT_IFNOT(nextCommitLSN > commitLSN, "Next Commit LSN {0} > Commit LSN {1}", nextCommitLSN, commitLSN);

    KHashSet<LONG64>::SPtr versionsKeepingItemAlive = nullptr;
    KHashSet<EnumerationCompletionResult::SPtr>::SPtr enumerationCompletionResultSet = nullptr;

    versionListLock_.AcquireShared();
    {
        KFinally([&] {versionListLock_.ReleaseShared(); });

        auto first = FirstBlockingReader(commitLSN, nextCommitLSN);
        if (first == versions_.end())
        {
            return TryRemoveVersionResult::Create(true, GetThisAllocator(), result);
        }

        status = KHashSet<LONG64>::Create(DefaultHashSetSize, K_DefaultHashFunction, GetThisAllocator(), versionsKeepingItemAlive);
        RETURN_ON_FAILURE(status);
        auto last = versions_.upper_bound(nextCommitLSN);
        for (auto it = first; it != last; ++it)
        {
            LONG64 visibility = it->first;
            versionsKeepingItemAlive->TryAdd(visibility);
            NotificationKey::SPtr notificationKeySPtr;
            status = NotificationKey::Create(stateProviderId, visibility, GetThisAllocator(), notificationKeySPtr);

            RETURN_ON_FAILURE(status);

            bool isAdded = registeredNotifications_->TryAdd(notificationKeySPtr, BYTE_MAX);
            if (isAdded == false)
            {
                continue;
            }

            if (enumerationCompletionResultSet == nullptr)
            {
                status = KHashSet<EnumerationCompletionResult::SPtr>::Create(
                    DefaultHashSetSize,
                    Hash,
                    Equals,
                    GetThisAllocator(), enumerationCompletionResultSet);

                RETURN_ON_FAILURE(status);
            }

            auto const& acs = it->second.removed;
            ProcessNotificationTask(*acs, *notificationKeySPtr);

            EnumerationCompletionResult::SPtr enumerationCompletionResult = nullptr;
            status = EnumerationCompletionResult::Create(visibility, *acs, GetThisAllocator(), enumerationCompletionResult);

            RETURN_ON_FAILURE(status);

            enumerationCompletionResultSet->TryAdd(enumerationCompletionResult);
        }
    }

    status = TryRemoveVersionResult::Create(
        false,
        versionsKeepingItemAlive.RawPtr(),
        enumerationCompletionResultSet.RawPtr(),
        GetThisAllocator(),
        result);

    return status;
}

Awaitable<NTSTATUS> VersionManager::RegisterAsync(__out FABRIC_SEQUENCE_NUMBER & vsn) noexcept
{
    KShared$ApiEntry();

    vsn = FABRIC_INVALID_SEQUENCE_NUMBER;
    NTSTATUS status = STATUS_SUCCESS;
    CompletionTask::SPtr snapLastDispatchingBarrier = lastDispatchingBarrier_.Get();

    if (snapLastDispatchingBarrier != nullptr)
    {
        co_await snapLastDispatchingBarrier->AwaitCompletion();
    }

    IVersionProvider::SPtr loggingReplicator = this->versionProviderSPtr_->TryGetTarget();
    ASSERT_IFNOT(loggingReplicator != nullptr, "LoggingReplicator could not have closed.");

    versionListLock_.AcquireExclusive();
    {
        KFinally([&] {versionListLock_.ReleaseExclusive(); });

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
            AwaitableCompletionSource<LONG64>::SPtr acs;
            status = AwaitableCompletionSource<LONG64>::Create(GetThisAllocator(), VERSION_MANAGER_TAG, acs);

            CO_RETURN_ON_FAILURE(status);

            try { versions_.emplace_hint(versions_.end(), vsn, Readers{1, std::move(acs)}); }
            catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }
        }
    }

    co_return status;
}

NTSTATUS VersionManager::UnRegister(__in FABRIC_SEQUENCE_NUMBER visibilityVersionNumber) noexcept
{
    AwaitableCompletionSource<LONG64>::SPtr notification = nullptr;

    versionListLock_.AcquireExclusive();
    {
        KFinally([&] {versionListLock_.ReleaseExclusive(); });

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
    __in LONG32 versionCount,
    __in LONG32 notificationCount,
    __in LONG32 registeredNotificationsCount)
{
    versionListLock_.AcquireShared();
    KFinally([&] { versionListLock_.ReleaseShared(); });
    size_t count = 0;
    for (auto const& [_, readers] : versions_) { count += readers.count; }
    return std::cmp_equal(count, versionCount) && std::cmp_equal(versions_.size(), notificationCount) &&
           std::cmp_equal(registeredNotifications_->Count, registeredNotificationsCount);
}

VersionManager::Versions::const_iterator VersionManager::FirstBlockingReader(LONG64 version, LONG64 nextVersion) const
{
    auto it = versions_.lower_bound(version);
    return it != versions_.end() && it->first < nextVersion ? it : versions_.end();
}

Task VersionManager::ProcessNotificationTask(
    __in AwaitableCompletionSource<LONG64> & acs,
    __in NotificationKey & key)
{
    KShared$ApiEntry();

    // Snap the inputs before we await the snapshot release since we need to keep them alive.
    NotificationKey::SPtr tmpKey(&key);
    AwaitableCompletionSource<LONG64>::SPtr tmpACS(&acs);

    co_await tmpACS->GetAwaitable();

    byte outputByte;
    bool isRemoved = registeredNotifications_->TryRemove(tmpKey, outputByte);
    ASSERT_IFNOT(
        isRemoved,
        "Only one can register and only one can unregister. VSN: {0}",
        key.VisibilitySeqeuenceNumber);
    ASSERT_IFNOT(
        outputByte == BYTE_MAX,
        "Byte is always set to MaxValue. VSN: {0} Byte: {1}",
        key.VisibilitySeqeuenceNumber,
        outputByte);

    co_return;
}
