// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TestHooks { class TestHookContext; }

namespace Data
{
    namespace LoggingReplicator
    {
        class LoggingReplicatorImpl;

        // Interface for the V1 replicator to talk to the logging Replicator
        struct IStateProvider
            : public Utilities::IDisposable
        {
            K_SHARED_INTERFACE(IStateProvider)

        public:

            static SPtr Create(LoggingReplicatorImpl & replicator, KAllocator & allocator);

            class AsyncOnDataLossContext;
            class AsyncUpdateEpochContext;

            virtual Common::SfResult CreateAsyncOnDataLossContext(KSharedPtr<AsyncOnDataLossContext> & asyncContext) = 0;
            virtual Common::SfResult CreateAsyncUpdateEpochContext(KSharedPtr<AsyncUpdateEpochContext> & asyncContext) = 0;

            virtual Common::SfResult GetCopyContext(TxnReplicator::IOperationDataStream::SPtr & copyContextStream) = 0;

            virtual Common::SfResult GetCopyState(
                FABRIC_SEQUENCE_NUMBER uptoSequenceNumber,
                TxnReplicator::OperationDataStream & copyContextStream,
                TxnReplicator::IOperationDataStream::SPtr & copyStateStream) = 0;

            virtual Common::SfResult GetLastCommittedSequenceNumber(FABRIC_SEQUENCE_NUMBER * lsn) = 0;

            virtual void Test_SetTestHookContext(TestHooks::TestHookContext const &)
            {
                CODING_ASSERT("Test_SetTestHookContext not implemented");
            }
        };
    }
}
