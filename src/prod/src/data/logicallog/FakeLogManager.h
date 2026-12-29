// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "ILogManagerHandle.h"

namespace Data
{
    namespace Log
    {
        class FakeLogManager 
            : public KObject<FakeLogManager>
            , public KShared<FakeLogManager>
            , public ILogManagerHandle
        {
            K_FORCE_SHARED(FakeLogManager)
            K_SHARED_INTERFACE_IMP(ILogManagerHandle)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:

            KDeclareDefaultCreate(FakeLogManager, fakeLogManager, KTL_TAG_TEST);

            KtlLoggerMode get_Mode() const override { return KtlLoggerMode::InProc; }

            ktl::Awaitable<ktl::StatusCode> CloseAsync(ktl::CancellationToken const & cancellationToken) override
            {
                co_return STATUS_SUCCESS;
            }

            void Abort() override
            {
            }

            void Dispose() override
            {
                Abort();
            }

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenPhysicalLogAsync(
                KString const &,
                KGuid const &,
                std::int64_t,
                std::uint32_t,
                std::uint32_t,
                LogCreationFlags,
                ktl::CancellationToken const &,
                IPhysicalLogHandle::SPtr&) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenPhysicalLogAsync(
                ktl::CancellationToken const &,
                IPhysicalLogHandle::SPtr&) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> OpenPhysicalLogAsync(
                KString const &,
                KGuid const &,
                ktl::CancellationToken const &,
                IPhysicalLogHandle::SPtr&) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> OpenPhysicalLogAsync(
                ktl::CancellationToken const &,
                IPhysicalLogHandle::SPtr&) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> DeletePhysicalLogAsync(
                KString const &,
                KGuid const &,
                ktl::CancellationToken const &) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> DeletePhysicalLogAsync(ktl::CancellationToken const &) override
            {
                co_return STATUS_SUCCESS;
            }
        };
    }
}
