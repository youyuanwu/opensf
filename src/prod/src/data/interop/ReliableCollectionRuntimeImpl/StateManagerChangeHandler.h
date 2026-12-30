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
        KAllocator& allocator,
        TxnReplicator::ITransactionalReplicator *txnReplicator,
        fnNotifyStateManagerChangeCallback callback,
        fnCleanupContextCallback cleanupCallback,
        void* ctx,
        StateManagerChangeHandler::SPtr& result);

public :
    //
    // IStateManagerChangeHandler methods
    //
    virtual void OnRebuilt(
        TxnReplicator::ITransactionalReplicator & source,
        Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, KSharedPtr<TxnReplicator::IStateProvider2>>> & stateProviders);

    virtual void OnAdded(
        TxnReplicator::ITransactionalReplicator & source,
        TxnReplicator::ITransaction const & transaction,
        KUri const & stateProviderName,
        TxnReplicator::IStateProvider2 & stateProvider);

    virtual void OnRemoved(
        TxnReplicator::ITransactionalReplicator & source,
        TxnReplicator::ITransaction const & transaction,
        KUri const & stateProviderName,
        TxnReplicator::IStateProvider2 & stateProvider);

private:
    StateManagerChangeHandler(
        TxnReplicator::ITransactionalReplicator *txnReplicator,
        fnNotifyStateManagerChangeCallback callback,
        fnCleanupContextCallback cleanupCallback,
        void* ctx);

private:
    fnNotifyStateManagerChangeCallback notifyStateManagerChangeCallback_;
    fnCleanupContextCallback cleanupContextCallback_;
	TxnReplicator::ITransactionalReplicator *txnReplicator_;
    void* ctx_;
};

