// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "PhysicalLogTypes.h"
#include "ktllogger/SharedLogSettings.h"
#include "ktllogger/Constants.h"
#include "AllocationTags.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace ktl::kservice;
using namespace Data::Log;

Common::StringLiteral const TraceComponent("LogManagerHandle");

ktl::StatusCode GetStagingLogPath(
    /* [in] */ KStringView const & workDirectory,
    /* [in] */ KGuid const & partitionId,
    /* [in] */ std::int64_t replicaId,
    /* [in] */ KAllocator& allocator,
    /* [out] */ KString::CSPtr& path)
{
    ktl::StatusCode status;
    bool res;
    KString::SPtr stagingLogPath;

    KStringView const extension(L".stlog");

#if !defined(PLATFORM_UNIX)
    KStringView const windowsPrefix(L"\\??\\");
#endif

    std::uint32_t bufferSize =
        workDirectory.Length()
        + (workDirectory.PeekLast() == KVolumeNamespace::PathSeparatorChar ? 0 : 1)   // path separator
#if !defined(PLATFORM_UNIX)
        + windowsPrefix.Length()
#endif
        + KStringView::GuidLengthInChars                                            // partitionId
        + 1                                                                         // '_'
        + 19                                                                        // max digits for a LONGLONG
        + extension.Length()                                                        // extension including L'\0'
        + 12;                                                                       // extra buffer

    status = KString::Create(
        stagingLogPath,
        allocator,
        bufferSize);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    // Format: <workDir>/<partitionId>_<replicaId>.stlog

#if !defined(PLATFORM_UNIX)
    if (workDirectory.Length() < windowsPrefix.Length()
        || workDirectory.SubString(0, windowsPrefix.Length()) != windowsPrefix)
    {
        res = stagingLogPath->Concat(windowsPrefix);
        if (!res)
        {
            return STATUS_INSUFFICIENT_RESOURCES;
        }
    }
#endif

    res = stagingLogPath->Concat(workDirectory);
    if (!res)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (stagingLogPath->PeekLast() != KVolumeNamespace::PathSeparatorChar)
    {
        res = stagingLogPath->Concat(KVolumeNamespace::PathSeparator);
        if (!res)
        {
            return STATUS_INSUFFICIENT_RESOURCES;
        }
    }

    res = stagingLogPath->FromGUID(partitionId, true);
    if (!res)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    res = stagingLogPath->Concat(L"_");
    if (!res)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    res = stagingLogPath->FromLONGLONG(replicaId, true);
    if (!res)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    res = stagingLogPath->Concat(extension);
    if (!res)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    path = stagingLogPath.RawPtr();
    return STATUS_SUCCESS;
}

ktl::StatusCode CheckStagingLogPathLength(
    /* [in] */ Common::StringLiteral const & traceId,
    /* [in] */ KStringView const & stagingLogPath)
{
    // despite the documentation that it gives the length in code units (the size of which are encoding-defined), this gives
    // the length in WCHAR.  This is only correct when using the windows standard UCS-2 encoding, which has fixed-width code points,
    // each one 16-bit code unit.
    if (stagingLogPath.Length() > KtlLogManager::MaxPathnameLengthInChar - 1) // must leave room for null character
    {
        LogManagerHandle::WriteError(
            TraceComponent,
            "{0} - CheckStagingLogPathLength - Staging log path length exceeds maximum path length.  path: {1}, path length: {2}, Max length: {3}",
            traceId,
            stagingLogPath.operator const wchar_t *(),
            stagingLogPath.Length(),
            KtlLogManager::MaxPathnameLengthInChar - 1);

        return STATUS_INVALID_PARAMETER;
    }

    return STATUS_SUCCESS;
}

FAILABLE
LogManagerHandle::LogManagerHandle(
    /* [in] */ long id,
    /* [in] */ LogManager& owner,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
    /* [in] */ const opensf::utf16::code_unit* workDirectory)
    : KAsyncServiceBase()
    , KWeakRefType<LogManagerHandle>()
    , PartitionedReplicaTraceComponent(prId)
    , id_(id)
    , owner_(&owner)
{
    switch (owner_->ktlLoggerMode_)
    {
        case KtlLoggerMode::OutOfProc:
        {
            stagingLogPath_ = nullptr;
            break;
        }

        case KtlLoggerMode::InProc:
        {
            ktl::StatusCode status = GetStagingLogPath(
                workDirectory,
                prId.PartitionId,
                static_cast<std::int64_t>(prId.ReplicaId),
                GetThisAllocator(),
                stagingLogPath_);

            if (!ktl::status::succeeded(status))
            {
                SetConstructorStatus(status);

                owner_ = nullptr;

                return;
            }
            break;
        }

        default:
            KInvariant(false);
    }
}

LogManagerHandle::~LogManagerHandle()
{
    KAssert(owner_ == nullptr);
}

ktl::StatusCode LogManagerHandle::Create(
    /* [in] */ KAllocator& allocator,
    /* [in] */ long id,
    /* [in] */ LogManager& owner,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
    /* [in] */ const opensf::utf16::code_unit* workDirectory,
    /* [out] */ LogManagerHandle::SPtr& handle)
{
    ktl::StatusCode status;

    handle = _new(LOGMANAGER_HANDLE_TAG, allocator) LogManagerHandle(id, owner, prId, workDirectory);
    if (!handle)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);

        WriteError(
            TraceComponent,
            "{0} - Create - Failed to allocate LogManagerHandle",
            prId.TraceId);

        return status;
    }

    status = handle->Status();
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - Create - LogManagerHandle constructed with error status. Status: {1}",
            prId.TraceId,
            status);

        return std::move(handle)->Status();
    }

    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> LogManagerHandle::OpenAsync(/* [in] */ CancellationToken const& cancellationToken)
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

void LogManagerHandle::OnServiceOpen()
{
    SetDeferredCloseBehavior();

    CompleteOpen(STATUS_SUCCESS);
}

Awaitable<ktl::StatusCode> LogManagerHandle::CloseAsync(/* [in] */ CancellationToken const & cancellationToken)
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

void LogManagerHandle::OnServiceClose()
{
    CloseTask();
}

Task LogManagerHandle::CloseTask()
{
    KCoShared$ApiEntry(); // explicitly keep this alive

    ktl::StatusCode status = co_await owner_->OnCloseHandle(
        *PartitionedReplicaIdentifier,
        *this,
        CancellationToken::None);

    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - CloseTask - LogManager::OnCloseHandle failed. Status: {1}",
            TraceId,
            status);
    }

    owner_ = nullptr;

    CompleteClose(status);
}

void LogManagerHandle::Abort()
{
    AbortTask();
}

Task LogManagerHandle::AbortTask()
{
    KCoShared$ApiEntry(); // explicitly keep this alive

    if (IsOpen())
    {
        ktl::StatusCode status = co_await CloseAsync(CancellationToken::None);
        if (!ktl::status::succeeded(status))
        {
            if (status == STATUS_UNSUCCESSFUL && !IsOpen())
            {
                // This likely means that the LogicalLog was already closed when CloseAsync was initiated.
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

void LogManagerHandle::Dispose()
{
    Abort();
}

KGuid const & ToKGuid(/* [in] */ RvdLogId const & logId)
{
    return static_cast<KGuid&>(const_cast<RvdLogId&>(logId).GetReference());
}

ktl::Awaitable<ktl::StatusCode> LogManagerHandle::CreateAndOpenPhysicalLogAsync(
    /* [in] */ KString const & pathToCommonContainer,
    /* [in] */ KGuid const & physicalLogId,
    /* [in] */ std::int64_t containerSize,
    /* [in] */ std::uint32_t maximumNumberStreams,
    /* [in] */ std::uint32_t maximumLogicalLogBlockSize,
    /* [in] */ LogCreationFlags creationFlags,
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ IPhysicalLogHandle::SPtr& physicalLog)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;
    
    WriteInfo(
        TraceComponent,
        "{0} - CreateAndOpenPhysicalLogAsync - Creating physical log. Path0 {1} Path1 {2} Path3 {3} Id0 {4} Id1 {5}",
        PartitionedReplicaIdentifier->TraceId,
        pathToCommonContainer.operator const wchar_t *(),
        owner_->sharedLogName_ == nullptr ? L"" : owner_->sharedLogName_->operator const wchar_t *(),
        owner_->sharedLogSettings_ == nullptr ? L"" : owner_->sharedLogSettings_->Settings.Path,
        Common::Guid(physicalLogId),
        owner_->sharedLogSettings_ == nullptr ? Common::Guid::Empty() : Common::Guid(ToKGuid(owner_->sharedLogSettings_->Settings.LogContainerId)));
    
    switch (owner_->ktlLoggerMode_)
    {
        case KtlLoggerMode::OutOfProc:
        {
            status = co_await owner_->OnCreateAndOpenPhysicalLogAsync(
                *PartitionedReplicaIdentifier,
                pathToCommonContainer,
                physicalLogId,
                containerSize,
                maximumNumberStreams,
                maximumLogicalLogBlockSize,
                creationFlags,
                cancellationToken,
                physicalLog);
            break;
        }

        case KtlLoggerMode::InProc:
        {
            if (physicalLogId == KtlLogger::Constants::DefaultApplicationSharedLogId.AsGUID())
            {
                status = co_await CreateAndOpenStagingLogAsync(cancellationToken, physicalLog);
            }
            else
            {
                status = co_await owner_->OnCreateAndOpenPhysicalLogAsync(
                    *PartitionedReplicaIdentifier,
                    pathToCommonContainer,
                    physicalLogId,
                    containerSize,
                    maximumNumberStreams,
                    maximumLogicalLogBlockSize,
                    creationFlags,
                    cancellationToken,
                    physicalLog);
            }
            break;
        }

        default:
            KInvariant(false);
            co_return STATUS_UNSUCCESSFUL;
    }

    co_return status;
}

ktl::Awaitable<ktl::StatusCode> LogManagerHandle::CreateAndOpenPhysicalLogAsync(
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ IPhysicalLogHandle::SPtr& physicalLog)
{
    KCoService$ApiEntry(true);

    KInvariant(owner_->sharedLogSettings_ != nullptr);
    KInvariant(owner_->sharedLogName_ != nullptr);

    ktl::StatusCode status;
    KStringView const * name = nullptr;
    KGuid const & id = ToKGuid(owner_->sharedLogSettings_->Settings.LogContainerId);

    switch (owner_->ktlLoggerMode_)
    {
        case KtlLoggerMode::OutOfProc:
        {
            name = owner_->sharedLogName_.RawPtr();

            WriteInfo(
                TraceComponent,
                "{0} - CreateAndOpenPhysicalLogAsync - Creating physical log. Path0 {1} Path1 {2} Id0 {3} Id1 {4}",
                PartitionedReplicaIdentifier->TraceId,
                name->operator const wchar_t *(),
                owner_->sharedLogSettings_->Settings.Path,
                Common::Guid(id),
                Common::Guid(ToKGuid(owner_->sharedLogSettings_->Settings.LogContainerId)));

            status = co_await owner_->OnCreateAndOpenPhysicalLogAsync(
                *PartitionedReplicaIdentifier,
                *owner_->sharedLogName_,
                id,
                owner_->sharedLogSettings_->Settings.LogSize,
                owner_->sharedLogSettings_->Settings.MaximumNumberStreams,
                owner_->sharedLogSettings_->Settings.MaximumRecordSize,
                static_cast<LogCreationFlags>(owner_->sharedLogSettings_->Settings.Flags),
                cancellationToken,
                physicalLog);
            break;
        }

        case KtlLoggerMode::InProc:
        {
            if (id == KtlLogger::Constants::DefaultApplicationSharedLogId.AsGUID())
            {
                name = stagingLogPath_.RawPtr();
                status = co_await CreateAndOpenStagingLogAsync(cancellationToken, physicalLog);
            }
            else
            {
                name = owner_->sharedLogName_.RawPtr();

                status = co_await owner_->OnCreateAndOpenPhysicalLogAsync(
                    *PartitionedReplicaIdentifier,
                    *owner_->sharedLogName_,
                    id,
                    owner_->sharedLogSettings_->Settings.LogSize,
                    owner_->sharedLogSettings_->Settings.MaximumNumberStreams,
                    owner_->sharedLogSettings_->Settings.MaximumRecordSize,
                    static_cast<LogCreationFlags>(owner_->sharedLogSettings_->Settings.Flags),
                    cancellationToken,
                    physicalLog);
            }
            break;
        }

        default:
            KInvariant(false);
            co_return STATUS_UNSUCCESSFUL;
    }

    KInvariant(name != nullptr);
    if (!ktl::status::succeeded(status))
    {
        LogManagerHandle::WriteInfo(
            TraceComponent,
            "{0} - CreateAndOpenPhysicalLogAsync - {1} {2} {3}",
            TraceId,
            status,
            Common::Guid(id),
            name->operator wchar_t *());
    }

    co_return status;
}

ktl::Awaitable<ktl::StatusCode> LogManagerHandle::CreateAndOpenStagingLogAsync(
    /* [in] */ ktl::CancellationToken const & cancellationToken,
    /* [out] */ IPhysicalLogHandle::SPtr& physicalLog)
{
    KInvariant(owner_->ktlLoggerMode_ == KtlLoggerMode::InProc);
    KInvariant(stagingLogPath_ != nullptr);

    Common::Guid sharedLogId = Common::Guid::NewGuid();

    ktl::StatusCode status = CheckStagingLogPathLength(TraceId, *stagingLogPath_);
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await owner_->OnCreateAndOpenPhysicalLogAsync(
        *PartitionedReplicaIdentifier,
        *stagingLogPath_,
        sharedLogId.AsGUID(),
        256 * 1024 * 1024, // 256MB staging log
        256, // 256 maximum streams
        owner_->sharedLogSettings_->Settings.MaximumRecordSize,
        LogCreationFlags::UseNonSparseFile,
        cancellationToken,
        physicalLog);

    co_return status;
}

ktl::Awaitable<ktl::StatusCode> LogManagerHandle::OpenPhysicalLogAsync(
    /* [in] */ KString const & pathToCommonContainer,
    /* [in] */ KGuid const & physicalLogId,
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ IPhysicalLogHandle::SPtr& physicalLog)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;
    WriteInfo(
        TraceComponent,
        "{0} - OpenPhysicalLogAsync - Open physical log. Path {1} Id0 {2}",
        PartitionedReplicaIdentifier->TraceId,
        pathToCommonContainer.operator const wchar_t *(),
        Common::Guid(physicalLogId));

    switch (owner_->ktlLoggerMode_)
    {
        case KtlLoggerMode::OutOfProc:
        {
            status = co_await owner_->OnOpenPhysicalLogAsync(
                *PartitionedReplicaIdentifier,
                pathToCommonContainer,
                physicalLogId,
                cancellationToken,
                physicalLog);
            break;
        }

        case KtlLoggerMode::InProc:
        {
            if (physicalLogId == KtlLogger::Constants::DefaultApplicationSharedLogId.AsGUID())
            {
                status = co_await OpenStagingLogAsync(cancellationToken, physicalLog);
            }
            else
            {
                status = co_await owner_->OnOpenPhysicalLogAsync(
                    *PartitionedReplicaIdentifier,
                    pathToCommonContainer,
                    physicalLogId,
                    cancellationToken,
                    physicalLog);
            }
            break;
        }

        default:
            KInvariant(false);
            co_return STATUS_UNSUCCESSFUL;
    }
    
    co_return status;
}

ktl::Awaitable<ktl::StatusCode> LogManagerHandle::OpenPhysicalLogAsync(
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ IPhysicalLogHandle::SPtr& physicalLog)
{
    KCoService$ApiEntry(true);

    KInvariant(owner_->sharedLogSettings_ != nullptr);
    KInvariant(owner_->sharedLogName_ != nullptr);

    ktl::StatusCode status;
    KGuid const & id = ToKGuid(owner_->sharedLogSettings_->Settings.LogContainerId);

    WriteInfo(
        TraceComponent,
        "{0} - OpenPhysicalLogAsync - Open physical log.",
        PartitionedReplicaIdentifier->TraceId);    
    
    switch (owner_->ktlLoggerMode_)
    {
        case KtlLoggerMode::OutOfProc:
        {
            status = co_await owner_->OnOpenPhysicalLogAsync(
                *PartitionedReplicaIdentifier,
                *owner_->sharedLogName_,
                id,
                cancellationToken,
                physicalLog);
            break;
        }

        case KtlLoggerMode::InProc:
        {
            if (id == KtlLogger::Constants::DefaultApplicationSharedLogId.AsGUID())
            {
                status = co_await OpenStagingLogAsync(cancellationToken, physicalLog);
            }
            else
            {
                status = co_await owner_->OnOpenPhysicalLogAsync(
                    *PartitionedReplicaIdentifier,
                    *owner_->sharedLogName_,
                    id,
                    cancellationToken,
                    physicalLog);
            }
            break;
        }

        default:
            KInvariant(false);
            co_return STATUS_UNSUCCESSFUL;
    }

    co_return status;
}

ktl::Awaitable<ktl::StatusCode> LogManagerHandle::OpenStagingLogAsync(
    /* [in] */ ktl::CancellationToken const & cancellationToken,
    /* [out] */ IPhysicalLogHandle::SPtr& physicalLog)
{
    KInvariant(owner_->ktlLoggerMode_ == KtlLoggerMode::InProc);
    KInvariant(stagingLogPath_ != nullptr);

    ktl::StatusCode status = CheckStagingLogPathLength(TraceId, *stagingLogPath_);
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await owner_->OnOpenPhysicalLogAsync(
        *PartitionedReplicaIdentifier,
        *stagingLogPath_,
        Common::Guid::NewGuid().AsGUID(), // choose a random guid for uniqueness in the logs table, the underlying open will just use the path
        cancellationToken,
        physicalLog);

    co_return status;
}

ktl::Awaitable<ktl::StatusCode> LogManagerHandle::DeletePhysicalLogAsync(
    /* [in] */ KString const & pathToCommonPhysicalLog,
    /* [in] */ KGuid const & physicalLogId,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;

    switch (owner_->ktlLoggerMode_)
    {
        case KtlLoggerMode::OutOfProc:
        {
            WriteInfo(
                TraceComponent,
                "{0} - DeletePhysicalLogAsync - Deleting physical log. Path0 {1} Path1 {2} Path2 {3} Id0 {4} Id1 {5}",
                PartitionedReplicaIdentifier->TraceId,
                pathToCommonPhysicalLog.operator const wchar_t *(),
                owner_->sharedLogName_ == nullptr ? L"" : owner_->sharedLogName_->operator const wchar_t *(),
                owner_->sharedLogSettings_ == nullptr ? L"" : owner_->sharedLogSettings_->Settings.Path,
                Common::Guid(physicalLogId),
                owner_->sharedLogSettings_ == nullptr ? Common::Guid::Empty() : Common::Guid(ToKGuid(owner_->sharedLogSettings_->Settings.LogContainerId)));

            status = co_await owner_->OnDeletePhysicalLogAsync(
                *PartitionedReplicaIdentifier,
                pathToCommonPhysicalLog,
                physicalLogId,
                cancellationToken);
            break;
        }

        case KtlLoggerMode::InProc:
        {
            if (physicalLogId == KtlLogger::Constants::DefaultApplicationSharedLogId.AsGUID())
            {
                status = co_await DeleteStagingLogAsync(cancellationToken);
            }
            else
            {
                status = co_await owner_->OnDeletePhysicalLogAsync(
                    *PartitionedReplicaIdentifier,
                    pathToCommonPhysicalLog,
                    physicalLogId,
                    cancellationToken);
            }
            break;
        }

        default:
            KInvariant(false);
    }

    co_return status;
}

ktl::Awaitable<ktl::StatusCode> LogManagerHandle::DeletePhysicalLogAsync(
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);

    KInvariant(owner_->sharedLogSettings_ != nullptr);
    KInvariant(owner_->sharedLogName_ != nullptr);

    ktl::StatusCode status;
    KGuid const & id = ToKGuid(owner_->sharedLogSettings_->Settings.LogContainerId);

    switch (owner_->ktlLoggerMode_)
    {
        case KtlLoggerMode::OutOfProc:
        {
            WriteInfo(
                TraceComponent,
                "{0} - DeletePhysicalLogAsync - Deleting physical log. Path0 {1} Path1 {2} Id0 {3}",
                PartitionedReplicaIdentifier->TraceId,
                owner_->sharedLogName_->operator const wchar_t *(),
                owner_->sharedLogSettings_->Settings.Path,
                Common::Guid(id));

            status = co_await owner_->OnDeletePhysicalLogAsync(
                *PartitionedReplicaIdentifier,
                *owner_->sharedLogName_,
                id,
                cancellationToken);
            break;
        }

        case KtlLoggerMode::InProc:
        {
            if (id == KtlLogger::Constants::DefaultApplicationSharedLogId.AsGUID())
            {
                status = co_await DeleteStagingLogAsync(cancellationToken);
            }
            else
            {
                status = co_await owner_->OnDeletePhysicalLogAsync(
                    *PartitionedReplicaIdentifier,
                    *owner_->sharedLogName_,
                    id,
                    cancellationToken);
            }
            break;
        }

        default:
            KInvariant(false);
            co_return STATUS_UNSUCCESSFUL;
    }

    co_return status;
}

ktl::Awaitable<ktl::StatusCode> LogManagerHandle::DeleteStagingLogAsync(
    /* [in] */ ktl::CancellationToken const & cancellationToken)
{
    KInvariant(owner_->ktlLoggerMode_ == KtlLoggerMode::InProc);
    KInvariant(stagingLogPath_ != nullptr);

    ktl::StatusCode status = CheckStagingLogPathLength(TraceId, *stagingLogPath_);
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await owner_->OnDeletePhysicalLogAsync(
        *PartitionedReplicaIdentifier,
        *stagingLogPath_,
        Common::Guid::Empty().AsGUID(),
        cancellationToken);

    co_return status;
}
