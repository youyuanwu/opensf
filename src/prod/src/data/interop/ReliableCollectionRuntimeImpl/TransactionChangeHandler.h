// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "RuntimeApiTypes.h"

class TransactionChangeHandler 
    : public KObject<TransactionChangeHandler>
    , public KShared<TransactionChangeHandler>
    , public TxnReplicator::ITransactionChangeHandler
{
    K_FORCE_SHARED(TransactionChangeHandler);
    K_SHARED_INTERFACE_IMP(ITransactionChangeHandler);

public:
    static HRESULT Create(
        /* [in] */ KAllocator& allocator,
        /* [in] */ TxnReplicator::ITransactionalReplicator *txnReplicator,
        /* [in] */ fnNotifyTransactionChangeCallback callback,
        /* [in] */ fnCleanupContextCallback cleanupCallback,
        /* [in] */ void* ctx,
        /* [out] */ TransactionChangeHandler::SPtr& result);

public :
    //
    // ITransactionChangeHandler methods
    //
    virtual void OnTransactionCommitted(
        /* [in] */ TxnReplicator::ITransactionalReplicator & source,
        /* [in] */ TxnReplicator::ITransaction const & transaction);

private:
    TransactionChangeHandler(
        /* [in] */ TxnReplicator::ITransactionalReplicator *txnReplicator,
        /* [in] */ fnNotifyTransactionChangeCallback callback,
        /* [in] */ fnCleanupContextCallback cleanupCallback,
        /* [in] */ void* ctx);

private:
    fnNotifyTransactionChangeCallback notifyTransactionChangeCallback_;
    fnCleanupContextCallback cleanupContextCallback_;
    TxnReplicator::ITransactionalReplicator *txnReplicator_;
    void* ctx_;
};

