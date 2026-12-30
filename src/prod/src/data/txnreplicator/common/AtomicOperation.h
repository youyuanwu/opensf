// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    //
    // Represents an atomic operation which is equivalent to a V1 replicator operation as there is no undo/rollback
    //
    class AtomicOperation 
        : public TransactionBase
    {
        K_FORCE_SHARED(AtomicOperation)

            friend class TransactionBase;

    public:

        //
        // Invoked when users create atomic operations
        //
        static AtomicOperation::SPtr CreateAtomicOperation(
            /* [in] */ ITransactionManager & replicator,
            /* [in] */ KAllocator & allocator);

        //
        // Test only method.
        //
        static AtomicOperation::SPtr CreateAtomicOperation(
            /* [in] */ std::int64_t transactionId,
            /* [in] */ bool isPrimaryTransaction,
            /* [in] */ KAllocator & allocator);

        //
        // The only operation that associated with an atomic operation.
        // If the API is invoked a second time on the same object, an invalid exception is thrown
        //
        ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
            /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
            /* [in][optional] */ Data::Utilities::OperationData const * const undo,
            /* [in][optional] */ Data::Utilities::OperationData const * const redo,
            /* [in] */ std::int64_t stateProviderId,
            /* [in][optional] */ OperationContext const * const operationContext) noexcept;

    private:

        AtomicOperation(
            /* [in] */ std::int64_t transactionId,
            /* [in] */ bool isPrimaryTransaction);

        AtomicOperation(
            /* [in] */ ITransactionManager & transactionalReplicator,
            /* [in] */ std::int64_t transactionId,
            /* [in] */ bool isPrimaryTransaction);
    };
}
