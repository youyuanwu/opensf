// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    struct IStateProviderMap
    {
        K_SHARED_INTERFACE(IStateProviderMap)

    public:
        /// <summary>
        /// Gets the given state provider registered with the state manager.
        /// </summary>
        /// <returns>
        /// If the state provider exists, return STATUS_SUCCESS and a valid SPtr to the requested ISP2 when get is successful.
        /// If not, return SF_STATUS_NAME_DOES_NOT_EXIST NTSTATUS error code and null SPtr to the reqeusted ISP2.
        /// </returns>
        virtual ktl::StatusCode Get(
            /* [in] */ KUriView const & stateProviderName,
            /* [out] */ IStateProvider2::SPtr & stateProvider) noexcept = 0;

        /// <summary>
        /// Adds a state provider from the state manager.
        /// </summary>
        /// If the state provider exists, return SF_STATUS_NAME_ALREADY_EXISTS NTSTATUS error code.
        /// If not, return STATUS_SUCCESS when add is successful.
        virtual ktl::Awaitable<ktl::StatusCode> AddAsync(
            /* [in] */ Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in] */ KStringView const & stateProvider,
            /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters = nullptr,
            /* [in][optional] */ Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            /* [in][optional] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept = 0;

        /// <summary>
        /// Removes a state provider from the state manager.
        /// </summary>
        /// If the state provider exists, return STATUS_SUCCESS when remove is successful.
        /// If not, return SF_STATUS_NAME_DOES_NOT_EXIST NTSTATUS error code.
        virtual ktl::Awaitable<ktl::StatusCode> RemoveAsync(
            /* [in] */ Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in][optional] */ Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            /* [in][optional] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept = 0;

        /// <summary>
        /// Gets state providers registered with the state manager.
        /// </summary>
        virtual ktl::StatusCode CreateEnumerator(
            /* [in] */ bool parentsOnly,
            /* [out] */ Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, IStateProvider2::SPtr>>::SPtr & outEnumerator) noexcept = 0;

        /// <summary>
        /// Get the state provider from the state manager if it exists, otherwise add the state provider to
        /// the state manager. Function gets the read lock to check state provider existence. If not exists, release the read lock 
        /// and acquire the write lock to add the state provider. The read is repeatable.
        /// </summary>
        /// <returns>
        /// If the state provider exists, set a valid SPtr to the requested ISP2 when get is successful, return STATUS_SUCCESS
        /// and set out parameter alreadyExist as true.
        /// If not, set added SPtr to the reqeusted ISP2 when add is successful, return STATUS_SUCCESS and set out parameter
        /// alreadyExist as false
        /// If any exception is caught, return a NTSTATUS error code.
        /// </returns>
        virtual ktl::Awaitable<ktl::StatusCode> GetOrAddAsync(
            /* [in] */ Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in] */ KStringView const & stateProviderTypeName,
            /* [out] */ IStateProvider2::SPtr & stateProvider,
            /* [out] */ bool & alreadyExist,
            /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters = nullptr,
            /* [in][optional] */ Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            /* [in][optional] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept = 0;
    };
}
