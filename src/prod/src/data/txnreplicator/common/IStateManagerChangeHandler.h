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
            /* [in] */ ITransactionalReplicator & source,
            /* [in] */ Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, KSharedPtr<IStateProvider2>>> & stateProviders) = 0;

        virtual void OnAdded(
            /* [in] */ ITransactionalReplicator & source,
            /* [in] */ ITransaction const & transaction,
            /* [in] */ KUri const & stateProviderName,
            /* [in] */ IStateProvider2 & stateProvider) = 0;

        virtual void OnRemoved(
            /* [in] */ ITransactionalReplicator & source,
            /* [in] */ ITransaction const & transaction,
            /* [in] */ KUri const & stateProviderName,
            /* [in] */ IStateProvider2 & stateProvider) = 0;
    };
}
