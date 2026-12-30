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
                /* [in] */ KGuid const & logicalLogId,
                /* [in][optional] */ KString::CSPtr & optionalLogStreamAlias,
                /* [in] */ KString const & path,
                /* [in][optional] */ KBuffer::SPtr securityDescriptor,
                /* [in] */ std::int64_t maximumSize,
                /* [in] */ std::uint32_t maximumBlockSize,
                /* [in] */ LogCreationFlags creationFlags,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ ILogicalLog::SPtr& logicalLog) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> OpenLogicalLogAsync(
                /* [in] */ KGuid const & logicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ ILogicalLog::SPtr& logicalLog) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> DeleteLogicalLogAsync(
                /* [in] */ KGuid const & logicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> DeleteLogicalLogOnlyAsync(
                /* [in] */ KGuid const & logicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> AssignAliasAsync(
                /* [in] */ KGuid const & logicalLogId,
                /* [in] */ KString const & alias,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> ResolveAliasAsync(
                /* [in] */ KString const & alias,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ KGuid& logicalLogId) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> RemoveAliasAsync(
                /* [in] */ KString const & alias,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> ReplaceAliasLogsAsync(
                /* [in] */ KString const & sourceLogAliasName,
                /* [in] */ KString const & logAliasName,
                /* [in] */ KString const & backupLogAliasName,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> RecoverAliasLogsAsync(
                /* [in] */ KString const & sourceLogAliasName,
                /* [in] */ KString const & logAliasName,
                /* [in] */ KString const & backupLogAliasName,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ KGuid& logicalLogId) override
            {
                co_return STATUS_SUCCESS;
            }
        };
    }
}
