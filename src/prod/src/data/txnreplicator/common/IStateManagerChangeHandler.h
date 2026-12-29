// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    struct IStateManagerChangeHandler
    {
        K_SHARED_INTERFACE(IStateManagerChangeHandler)

    public:
        virtual void OnRebuilt(
            ITransactionalReplicator & source,
            Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, KSharedPtr<IStateProvider2>>> & stateProviders) = 0;

        virtual void OnAdded(
            ITransactionalReplicator & source,
            ITransaction const & transaction,
            KUri const & stateProviderName,
            IStateProvider2 & stateProvider) = 0;

        virtual void OnRemoved(
            ITransactionalReplicator & source,
            ITransaction const & transaction,
            KUri const & stateProviderName,
            IStateProvider2 & stateProvider) = 0;
    };
}
