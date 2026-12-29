// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "IPhysicalLogHandle.h"

namespace Data
{
    namespace Log
    {
        class FakePhysicalLog
            : public KObject<FakePhysicalLog>
            , public KShared<FakePhysicalLog>
            , public IPhysicalLogHandle
        {
            K_FORCE_SHARED(FakePhysicalLog)
            K_SHARED_INTERFACE_IMP(IPhysicalLogHandle)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:

            KDeclareDefaultCreate(FakePhysicalLog, fakePhysicalLog, KTL_TAG_TEST);

            void Dispose() override
            {

            }

            void Abort() override
            {

            }

            ktl::Awaitable<ktl::StatusCode> CloseAsync(ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenLogicalLogAsync(
                KGuid const & logicalLogId,
                KString::CSPtr & optionalLogStreamAlias,
                KString const & path,
                KBuffer::SPtr securityDescriptor,
                std::int64_t maximumSize,
                std::uint32_t maximumBlockSize,
                LogCreationFlags creationFlags,
                ktl::CancellationToken const & cancellationToken,
                ILogicalLog::SPtr& logicalLog) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> OpenLogicalLogAsync(
                KGuid const & logicalLogId,
                ktl::CancellationToken const & cancellationToken,
                ILogicalLog::SPtr& logicalLog) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> DeleteLogicalLogAsync(
                KGuid const & logicalLogId,
                ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> DeleteLogicalLogOnlyAsync(
                KGuid const & logicalLogId,
                ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> AssignAliasAsync(
                KGuid const & logicalLogId,
                KString const & alias,
                ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> ResolveAliasAsync(
                KString const & alias,
                ktl::CancellationToken const & cancellationToken,
                KGuid& logicalLogId) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> RemoveAliasAsync(
                KString const & alias,
                ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> ReplaceAliasLogsAsync(
                KString const & sourceLogAliasName,
                KString const & logAliasName,
                KString const & backupLogAliasName,
                ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> RecoverAliasLogsAsync(
                KString const & sourceLogAliasName,
                KString const & logAliasName,
                KString const & backupLogAliasName,
                ktl::CancellationToken const & cancellationToken,
                KGuid& logicalLogId) override
            {
                co_return STATUS_SUCCESS;
            }
        };
    }
}
