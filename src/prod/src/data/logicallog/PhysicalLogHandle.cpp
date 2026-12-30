// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "PhysicalLogTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace ktl::kservice;
using namespace Data;
using namespace Data::Log;
using namespace Data::Utilities;

Common::StringLiteral const TraceComponent("PhysicalLogHandle");

PhysicalLogHandle::PhysicalLogHandle(
    /* [in] */ LogManager& manager,
    /* [in] */ PhysicalLog& owner,
    /* [in] */ std::int64_t id,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId)
    : KAsyncServiceBase()
    , KWeakRefType<PhysicalLogHandle>()
    , PartitionedReplicaTraceComponent(prId)
    , manager_(&manager)
    , owner_(&owner)
    , id_(id)
{
}

PhysicalLogHandle::~PhysicalLogHandle()
{
}

ktl::StatusCode PhysicalLogHandle::Create(
    /* [in] */ std::uint32_t allocationTag,
    /* [in] */ KAllocator& allocator,
    /* [in] */ LogManager& manager,
    /* [in] */ PhysicalLog& owner,
    /* [in] */ std::int64_t id,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
    /* [out] */ PhysicalLogHandle::SPtr& handle)
{
    ktl::StatusCode status;

    handle = _new(allocationTag, allocator) PhysicalLogHandle(manager, owner, id, prId);
    if (!handle)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);

        WriteError(
            TraceComponent,
            "{0} - Create - Failed to allocate PhysicalLogHandle",
            prId.TraceId);

        return status;
    }

    status = handle->Status();
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - Create - PhysicalLogHandle constructed with error status. Status: {1}",
            prId.TraceId,
            status);

        return std::move(handle)->Status();
    }

    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::OpenAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    ktl::StatusCode status;

    OpenAwaiter::SPtr awaiter;
    status = OpenAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        nullptr,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - OpenAsync - failed to create OpenAwaiter. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}

void PhysicalLogHandle::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    CompleteOpen(STATUS_SUCCESS);
}

void PhysicalLogHandle::Dispose()
{
    Abort();
}

void PhysicalLogHandle::Abort()
{
    AbortTask();
}

Task PhysicalLogHandle::AbortTask()
{
    KCoShared$ApiEntry();

    if (IsOpen())
    {
        ktl::StatusCode status = co_await CloseAsync(CancellationToken::None);
        if (!ktl::status::succeeded(status))
        {
            if (status == STATUS_UNSUCCESSFUL && !IsOpen())
            {
                // This likely means that the logicallog was already closed when CloseAsync was initiated.
                WriteInfo(
                    TraceComponent,
                    "{0} - AbortTask - CloseAsync failed during abort (likely already closed).  Status: {1}",
                    TraceId,
                    status);
            }
            else
            {
                WriteWarning(
                    TraceComponent,
                    "{0} - AbortTask - CloseAsync failed during abort.  Status: {1}",
                    TraceId,
                    status);
            }
        }
    }
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::CloseAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    ktl::StatusCode status;

    CloseAwaiter::SPtr awaiter;
    status = CloseAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        nullptr,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - CloseAsync - failed to create CloseAwaiter. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}

void PhysicalLogHandle::OnServiceClose()
{
    CloseTask();
}

Task PhysicalLogHandle::CloseTask()
{
    KCoShared$ApiEntry(); // explicitly keep this alive

    ktl::StatusCode status = co_await manager_->OnPhysicalLogHandleClose(
        *PartitionedReplicaIdentifier,
        *this,
        CancellationToken::None);

    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - CloseTask - LogManager::OnPhysicalLogHandleClose failed. Status: {1}",
            TraceId,
            status);
    }

    manager_ = nullptr;
    // owner_ = nullptr;  // todo: managed code keeps the reference, and it's used in the tests.  However we can probably workaround in the tests and null this here for safety

    CompleteClose(status);
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::CreateAndOpenLogicalLogAsync(
    /* [in] */ KGuid const & logicalLogId,
    /* [in][optional] */ KString::CSPtr & optionalLogStreamAlias,
    /* [in] */ KString const & path,
    /* [in] */ KBuffer::SPtr securityDescriptor,
    /* [in] */ std::int64_t maximumSize,
    /* [in] */ std::uint32_t maximumBlockSize,
    /* [in] */ LogCreationFlags creationFlags,
    /* [in] */ CancellationToken const& cancellationToken,
    /* [out] */ ILogicalLog::SPtr& logicalLog)
{
    KCoService$ApiEntry(true);

    // todo: remove temp vars when oom  bug is fixed
    auto& tmpLogicalLogId = logicalLogId;
    auto& tmpOptionalLogStreamAlias = optionalLogStreamAlias;
    auto& tmpPath = path;
    auto& tmpSecurityDescriptor = securityDescriptor;
    auto& tmpMaximumSize = maximumSize;
    auto& tmpMaximumBlockSize = maximumBlockSize;

    co_return co_await owner_->OnCreateAndOpenLogicalLogAsync(
        *PartitionedReplicaIdentifier,
        *this,
        tmpLogicalLogId,
        tmpOptionalLogStreamAlias,
        tmpPath,
        tmpSecurityDescriptor,
        tmpMaximumSize,
        tmpMaximumBlockSize,
        creationFlags,
        cancellationToken,
        logicalLog);
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::OpenLogicalLogAsync(
    /* [in] */ KGuid const & logicalLogId,
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ ILogicalLog::SPtr& logicalLog)
{
    KCoService$ApiEntry(true);

    co_return co_await owner_->OnOpenLogicalLogAsync(
        *PartitionedReplicaIdentifier,
        *this,
        logicalLogId,
        cancellationToken,
        logicalLog);
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::DeleteLogicalLogAsync(
    /* [in] */ KGuid const & logicalLogId,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status;
    
    switch (manager_->ktlLoggerMode_)
    {
        case KtlLoggerMode::OutOfProc:
        {
            status = co_await DeleteLogicalLogOnlyAsync(logicalLogId, cancellationToken);
            break;
        }

        case KtlLoggerMode::InProc:
        {
            status = co_await owner_->manager_->DeleteLogicalLogAndMaybeDeletePhysicalLog(
                *PartitionedReplicaIdentifier,
                *this,
                *(owner_->underlyingContainer_),
                *(owner_->path_),
                owner_->Id,
                logicalLogId,
                cancellationToken);
            break;
        }

        default:
            KInvariant(false);
            co_return STATUS_UNSUCCESSFUL;
    }

    co_return status;
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::DeleteLogicalLogOnlyAsync(
    /* [in] */ KGuid const & logicalLogId,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;
    KtlLogContainer::AsyncDeleteLogStreamContext::SPtr context;

    status = owner_->underlyingContainer_->CreateAsyncDeleteLogStreamContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - failed to allocate DeleteLogStream context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    status = co_await context->DeleteLogStreamAsync(logicalLogId, nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteInfo(
            TraceComponent,
            "{0} - failed to delete log stream. id: {1}, status: {2}",
            TraceId,
            Common::Guid(logicalLogId),
            status);
    }

    co_return status;
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::AssignAliasAsync(
    /* [in] */ KGuid const & logicalLogId,
    /* [in] */ KString const & alias,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status;
    KtlLogContainer::AsyncAssignAliasContext::SPtr context;

    status = owner_->underlyingContainer_->CreateAsyncAssignAliasContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - failed to allocate AssignAlias context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    auto aliasCSPtr = KString::CSPtr(&alias);
    status = co_await context->AssignAliasAsync(aliasCSPtr, logicalLogId, nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - failed to assign alias. id: {1}, alias: {2}, status: {3}",
            TraceId,
            Common::Guid(logicalLogId),
            ToStringLiteral(alias),
            status);
    }

    co_return status;
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::ResolveAliasAsync(
    /* [in] */ KString const & alias,
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ KGuid& logicalLogId)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;
    KtlLogContainer::AsyncResolveAliasContext::SPtr context;

    status = owner_->underlyingContainer_->CreateAsyncResolveAliasContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - failed to allocate ResolveAlias context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    RvdLogStreamId id;
    auto aliasCSPtr = KString::CSPtr(&alias);
    status = co_await context->ResolveAliasAsync(aliasCSPtr, &id, nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteInfo(
            TraceComponent,
            "{0} - failed to resolve alias. alias: {1}, status: {2}",
            TraceId,
            ToStringLiteral(alias),
            status);

        co_return status;
    }
    
    logicalLogId = id.Get();
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::RemoveAliasAsync(
    /* [in] */ KString const & alias,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;
    KtlLogContainer::AsyncRemoveAliasContext::SPtr context;

    status = owner_->underlyingContainer_->CreateAsyncRemoveAliasContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - failed to allocate RemoveAlias context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    auto aliasCSPtr = KString::CSPtr(&alias);
    status = co_await context->RemoveAliasAsync(aliasCSPtr, nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - failed to remove alias. alias: {1}, status: {2}",
            TraceId,
            ToStringLiteral(alias),
            status);
    }

    co_return status;
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::ReplaceAliasLogsAsync(
    /* [in] */ KString const & sourceLogAliasName,
    /* [in] */ KString const & logAliasName,
    /* [in] */ KString const & backupLogAliasName,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);

    co_return co_await owner_->OnReplaceAliasLogsAsync(
        *PartitionedReplicaIdentifier,
        sourceLogAliasName,
        logAliasName,
        backupLogAliasName,
        cancellationToken);
}

Awaitable<ktl::StatusCode> PhysicalLogHandle::RecoverAliasLogsAsync(
    /* [in] */ KString const & sourceLogAliasName,
    /* [in] */ KString const & logAliasName,
    /* [in] */ KString const & backupLogAliasName,
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ KGuid& logicalLogId)
{
    KCoService$ApiEntry(true);

    co_return co_await owner_->OnRecoverAliasLogsAsync(
        *PartitionedReplicaIdentifier,
        sourceLogAliasName,
        logAliasName,
        backupLogAliasName,
        cancellationToken,
        logicalLogId);
}
