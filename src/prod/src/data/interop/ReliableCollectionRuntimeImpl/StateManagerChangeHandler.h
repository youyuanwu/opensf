// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "RuntimeApiTypes.h"

class StateManagerChangeHandler 
    : public KObject<StateManagerChangeHandler>
    , public KShared<StateManagerChangeHandler>
    , public TxnReplicator::IStateManagerChangeHandler
{
    K_FORCE_SHARED(StateManagerChangeHandler);
    K_SHARED_INTERFACE_IMP(IStateManagerChangeHandler);

public:
    static HRESULT Create(
        /* [in] */ KAllocator& allocator,
        /* [in] */ TxnReplicator::ITransactionalReplicator *txnReplicator,
        /* [in] */ fnNotifyStateManagerChangeCallback callback,
        /* [in] */ fnCleanupContextCallback cleanupCallback,
        /* [in] */ void* ctx,
        /* [out] */ StateManagerChangeHandler::SPtr& result);

public :
    //
    // IStateManagerChangeHandler methods
    //
    virtual void OnRebuilt(
        /* [in] */ TxnReplicator::ITransactionalReplicator & source,
        /* [in] */ Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, KSharedPtr<TxnReplicator::IStateProvider2>>> & stateProviders);

    virtual void OnAdded(
        /* [in] */ TxnReplicator::ITransactionalReplicator & source,
        /* [in] */ TxnReplicator::ITransaction const & transaction,
        /* [in] */ KUri const & stateProviderName,
        /* [in] */ TxnReplicator::IStateProvider2 & stateProvider);

    virtual void OnRemoved(
        /* [in] */ TxnReplicator::ITransactionalReplicator & source,
        /* [in] */ TxnReplicator::ITransaction const & transaction,
        /* [in] */ KUri const & stateProviderName,
        /* [in] */ TxnReplicator::IStateProvider2 & stateProvider);

private:
    StateManagerChangeHandler(
        /* [in] */ TxnReplicator::ITransactionalReplicator *txnReplicator,
        /* [in] */ fnNotifyStateManagerChangeCallback callback,
        /* [in] */ fnCleanupContextCallback cleanupCallback,
        /* [in] */ void* ctx);

private:
    fnNotifyStateManagerChangeCallback notifyStateManagerChangeCallback_;
    fnCleanupContextCallback cleanupContextCallback_;
	TxnReplicator::ITransactionalReplicator *txnReplicator_;
    void* ctx_;
};

