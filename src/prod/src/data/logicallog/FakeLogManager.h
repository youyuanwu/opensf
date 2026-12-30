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

            ktl::Awaitable<ktl::StatusCode> CloseAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override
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
                /* [in] */ KString const &,
                /* [in] */ KGuid const &,
                /* [in] */ std::int64_t,
                /* [in] */ std::uint32_t,
                /* [in] */ std::uint32_t,
                /* [in] */ LogCreationFlags,
                /* [in] */ ktl::CancellationToken const &,
                /* [out] */ IPhysicalLogHandle::SPtr&) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenPhysicalLogAsync(
                /* [in] */ ktl::CancellationToken const &,
                /* [out] */ IPhysicalLogHandle::SPtr&) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> OpenPhysicalLogAsync(
                /* [in] */ KString const &,
                /* [in] */ KGuid const &,
                /* [in] */ ktl::CancellationToken const &,
                /* [out] */ IPhysicalLogHandle::SPtr&) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> OpenPhysicalLogAsync(
                /* [in] */ ktl::CancellationToken const &,
                /* [out] */ IPhysicalLogHandle::SPtr&) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> DeletePhysicalLogAsync(
                /* [in] */ KString const &,
                /* [in] */ KGuid const &,
                /* [in] */ ktl::CancellationToken const &) override
            {
                co_return STATUS_SUCCESS;
            }

            ktl::Awaitable<ktl::StatusCode> DeletePhysicalLogAsync(/* [in] */ ktl::CancellationToken const &) override
            {
                co_return STATUS_SUCCESS;
            }
        };
    }
}
