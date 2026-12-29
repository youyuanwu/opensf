// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    class Transaction
        : public TransactionBase
        , public ITransaction
    {
        K_FORCE_SHARED(Transaction)
        K_SHARED_INTERFACE_IMP(ITransaction)

        friend class LoggingReplicatorTests::TestTransaction;
        friend class TransactionBase;

    public:

        // Invoked when users create transactions
        static Transaction::SPtr CreateTransaction(
            ITransactionManager & replicator,
            KAllocator & allocator);

        //
        // Adds an operation in the context of this transaction
        //
        ktl::StatusCode AddOperation(
            Data::Utilities::OperationData const * const metaData,
            Data::Utilities::OperationData const * const undo,
            Data::Utilities::OperationData const * const redo,
            std::int64_t stateProviderId,
            OperationContext const * const operationContext) noexcept;

        ktl::Awaitable<ktl::StatusCode> CommitAsync() noexcept override;
 
        ktl::Awaitable<ktl::StatusCode> CommitAsync(
            Common::TimeSpan const & timeout,
            ktl::CancellationToken const & cancellationToken) noexcept override;

        ktl::Awaitable<ktl::StatusCode> GetVisibilitySequenceNumberAsync(FABRIC_SEQUENCE_NUMBER & vsn) noexcept;

        ktl::StatusCode Abort() noexcept override;

        void AbortBadTransaction() noexcept;

        ktl::StatusCode AbortDuringDispose() noexcept;

        void Dispose() override;

        __declspec (property(get = get_CommitLatencyWatch)) Common::Stopwatch CommitLatencyWatch;
        Common::Stopwatch get_CommitLatencyWatch() const { return commitLatencyWatch_; }

    private:

        class FirstOperation : public KObject<FirstOperation>, public KShared<FirstOperation>
        {
            K_FORCE_SHARED(FirstOperation)

        public:

            static FirstOperation::CSPtr Create(
                Data::Utilities::OperationData const * const metaData,
                Data::Utilities::OperationData const * const undo,
                Data::Utilities::OperationData const * const redo,
                std::int64_t stateProviderId,
                OperationContext const * const operationContext,
                KAllocator & allocator);

            __declspec(property(get = get_Metadata)) Data::Utilities::OperationData::CSPtr Metadata;
            Data::Utilities::OperationData::CSPtr get_Metadata() const
            {
                return metaData_;
            }

            __declspec(property(get = get_Undo)) Data::Utilities::OperationData::CSPtr Undo;
            Data::Utilities::OperationData::CSPtr get_Undo() const
            {
                return undo_;
            }

            __declspec(property(get = get_Redo)) Data::Utilities::OperationData::CSPtr Redo;
            Data::Utilities::OperationData::CSPtr get_Redo() const
            {
                return redo_;
            }

            __declspec(property(get = get_StateProdiverId)) std::int64_t StateProdiverId;
            std::int64_t get_StateProdiverId() const
            {
                return stateProviderId_;
            }

            __declspec(property(get = get_Context)) OperationContext::CSPtr Context;
            OperationContext::CSPtr get_Context() const
            {
                return context_;
            }

        private:

            FirstOperation(
                Data::Utilities::OperationData const * const metaData,
                Data::Utilities::OperationData const * const undo,
                Data::Utilities::OperationData const * const redo,
                std::int64_t stateProviderId,
                OperationContext const * const operationContext);

            Data::Utilities::OperationData::CSPtr metaData_;
            Data::Utilities::OperationData::CSPtr redo_;
            Data::Utilities::OperationData::CSPtr undo_;
            OperationContext::CSPtr context_;
            std::int64_t stateProviderId_;
        };

        Transaction(
            std::int64_t transactionId,
            bool isPrimaryTransaction);

        Transaction(
            ITransactionManager & transactionalReplicator,
            std::int64_t transactionId,
            bool isPrimaryTransaction);

        ktl::StatusCode PrivateAddOperation(
            Data::Utilities::OperationData const * const metaData,
            Data::Utilities::OperationData const * const undo,
            Data::Utilities::OperationData const * const redo,
            std::int64_t stateProviderId,
            OperationContext const * const operationContext) noexcept;

        ktl::Awaitable<ktl::StatusCode> PrivateCommitAsync(
            Common::TimeSpan const & timeout,
            ktl::CancellationToken const & cancellationToken) noexcept;

        ktl::Awaitable<void> PrivateAbortTask() noexcept;

        ktl::Awaitable<ktl::StatusCode> AbortTransactionAsync() noexcept;

        ktl::Awaitable<ktl::StatusCode> PrivateGetVisibilitySequenceNumberAsync(FABRIC_SEQUENCE_NUMBER & lsn) noexcept;

        Common::atomic_bool isReplicatorAbortingBadTransaction_;

        std::int64_t visibilityLsn_;

        FirstOperation::CSPtr firstOperation_;

        // Needed to unregister from version manager after commit/abort is done and the transaction is destructing
        KWeakRef<ITransactionManager>::SPtr transactionManagerForUnregistering_;

        Common::Stopwatch commitLatencyWatch_;
    };
}
