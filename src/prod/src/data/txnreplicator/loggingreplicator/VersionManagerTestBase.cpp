// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "stdafx.h"
#include "TestHeaders.h"

using namespace LoggingReplicatorTests;

LONG64 VersionManagerTestBase::get_BeforeUnRegisterFlag() const
{
    return beforeUnRegisterFlag_;
}

LONG64 VersionManagerTestBase::get_AfterUnRegisterFlag() const
{
    return afterUnRegisterFlag_;
}

TxnReplicator::TryRemoveVersionResult::SPtr VersionManagerTestBase::CreateExpectedTryRemoveResult(
    __in std::vector<LONG64>& set,
    __in std::vector<LONG64>& tasks,
    __in KAllocator & allocator)
{
    NTSTATUS status;

    TxnReplicator::TryRemoveVersionResult::Notifications notifications;
    if (!tasks.empty())
    {
        for (auto item : tasks)
        {
            ktl::AwaitableCompletionSource<LONG64>::SPtr acs = nullptr;
            status = ktl::AwaitableCompletionSource<LONG64>::Create(GetAllocator(), KTL_TAG_TEST, acs);
            ASSERT_IFNOT(NT_SUCCESS(status), "Failed to allocate AwaitableCompletionSource for enumerationCompletionResult");
            acs->SetResult(0);

            TxnReplicator::EnumerationCompletionResult::SPtr enumerationCompletionResultSPtr = nullptr;
            status = TxnReplicator::EnumerationCompletionResult::Create(item, *acs, GetAllocator(), enumerationCompletionResultSPtr);
            ASSERT_IFNOT(NT_SUCCESS(status), "Failed to allocate EnumerationCompletionResult");

            notifications.insert(std::move(enumerationCompletionResultSPtr));
        }
    }

    TxnReplicator::TryRemoveVersionResult::SPtr result = nullptr;
    TxnReplicator::TryRemoveVersionResult::Versions versions(set.begin(), set.end());
    TxnReplicator::TryRemoveVersionResult::Create(false, std::move(versions), std::move(notifications), allocator, result);
    return result;
}

ktl::Awaitable<void> VersionManagerTestBase::RegisterMultipleSnapshotsAsync(
    __in Data::LoggingReplicator::VersionManager& versionManager, 
    __in std::vector<LONG64>& barrierResponses)
{
    for (LONG64 barrierResponse : barrierResponses)
    {
        LONG64 visibilityNumber;
        co_await versionManager.RegisterAsync(visibilityNumber);
        ASSERT_IFNOT(visibilityNumber == barrierResponse, "Test bug. Incorrect visibility sequence number.");
    }

    co_return;
}

void VersionManagerTestBase::UnRegisterMultipleSnapshots(
    __in Data::LoggingReplicator::VersionManager& versionManager, 
    __in std::vector<LONG64>& barrierResponses,
    __in_opt bool withFlag)
{
    if (withFlag)
    {
        ASSERT_IFNOT(0 == beforeUnRegisterFlag_, "Test bug. Incorrect visibility sequence number.");
        beforeUnRegisterFlag_ = 1;
    }

    for (LONG64 barrierResponse : barrierResponses)
    {
        versionManager.UnRegister(barrierResponse);
    }

    if (withFlag)
    {
        ASSERT_IFNOT(0 == afterUnRegisterFlag_, "Test bug. Incorrect visibility sequence number.");
        afterUnRegisterFlag_ = 1;
    }
}

TxnReplicator::TryRemoveVersionResult::SPtr VersionManagerTestBase::TestTryRemoveVersion(
    __in Data::LoggingReplicator::VersionManager & versionManager, 
    __in LONG64 stateProviderId, 
    __in LONG64 version, 
    __in LONG64 versionNext, 
    __in TxnReplicator::TryRemoveVersionResult & expectedResult)
{
    TxnReplicator::TryRemoveVersionResult::SPtr result;
    versionManager.TryRemoveVersion(stateProviderId, version, versionNext, result);

    VerifyTryRemoveResult(*result, expectedResult);

    return result;
}

void VersionManagerTestBase::VerifyTryRemoveResult(
    __in TxnReplicator::TryRemoveVersionResult& inputResult,
    __in TxnReplicator::TryRemoveVersionResult& expectedResult)
{
    ASSERT_IFNOT(
        inputResult == expectedResult,
        "VerifyTryRemoveResult failed");

    for (auto const& current : inputResult.EnumerationCompletionNotifications)
    {
        ASSERT_IFNOT(!current->IsNotificationCompleted, "Notification should not have completed {0}", current->VisibilitySequenceNumber);
    }
}

void VersionManagerTestBase::VerifyState(
    __in Data::LoggingReplicator::VersionManager& versionManager,
    __in LONG32 retryCount,
    __in LONG32 versionCount,
    __in LONG32 notificationCount,
    __in LONG32 registeredNotificationsCount)
{
    for (LONG32 i = 0; i < retryCount; i++)
    {
        bool result = versionManager.Test_VerifyState(versionCount, notificationCount, registeredNotificationsCount);
        if (result)
        {
            return;
        }

        KTimer::SPtr timer;
        NTSTATUS status = KTimer::Create(timer, GetAllocator(), KTL_TAG_TEST);
        CODING_ERROR_ASSERT(NT_SUCCESS(status));

        ktl::Awaitable<NTSTATUS> awaitable = KTimer::StartTimerAsync(GetAllocator(), KTL_TAG_TEST, DefaultBackoff, nullptr);
        status = ktl::SyncAwait(awaitable);
        CODING_ERROR_ASSERT(NT_SUCCESS(status));
    }

    CODING_ERROR_ASSERT(false);
}

KAllocator& VersionManagerTestBase::GetAllocator()
{
    return underlyingSystemPtr_->PagedAllocator();
}

LONG64 VersionManagerTestBase::GetRandomLONG64()
{
    return static_cast<LONG64>(random_.Next());
}

VersionManagerTestBase::VersionManagerTestBase()
{
    NTSTATUS status = KtlSystem::Initialize(FALSE, &underlyingSystemPtr_);
    CODING_ERROR_ASSERT(NT_SUCCESS(status));

    underlyingSystemPtr_->SetStrictAllocationChecks(TRUE);
}

VersionManagerTestBase::~VersionManagerTestBase()
{
    underlyingSystemPtr_->Shutdown();
}
