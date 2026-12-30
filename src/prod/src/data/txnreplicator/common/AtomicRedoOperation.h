// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    //
    // Represents an atomic redo only operation which is equivalent to a V1 replicator operation as there is no undo/rollback
    // In addition, this operation provides a semantic that it can never be un-done. If ever this operation ends up being false progressed,
    // the primary will ensure that the state provider is never invoked to "undo" the effects of this operation. Instead, there is a full
    // copy.
    //
    class AtomicRedoOperation 
        : public TransactionBase
    {
        K_FORCE_SHARED(AtomicRedoOperation)

            friend class TransactionBase;

    public:

        //
        // Invoked when users create atomic redo operations
        //
        static AtomicRedoOperation::SPtr CreateAtomicRedoOperation(
            /* [in] */ ITransactionManager & replicator,
            /* [in] */ KAllocator & allocator);

        //
        // Invoked during recovery where replicator is re-creating atomic redo operations from disk
        //
        static AtomicRedoOperation::SPtr CreateAtomicRedoOperation(
            /* [in] */ std::int64_t transactionId,
            /* [in] */ bool isPrimaryTransaction,
            /* [in] */ KAllocator & allocator);
            
        //
        // The only operation that associated with an atomic operation.
        // If the API is invoked a second time on the same object, an invalid exception is thrown
        //
        ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
            /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
            /* [in][optional] */ Data::Utilities::OperationData const * const redo,
            /* [in] */ std::int64_t stateProviderId,
            /* [in][optional] */ OperationContext const * const operationContext) noexcept;

    private:

        AtomicRedoOperation(
            /* [in] */ std::int64_t transactionId,
            /* [in] */ bool isPrimaryTransaction);

        AtomicRedoOperation(
            /* [in] */ ITransactionManager & replicator,
            /* [in] */ std::int64_t transactionId,
            /* [in] */ bool isPrimaryTransaction);
    };
}
