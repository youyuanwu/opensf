// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        class SerialLogRecordsDispatcher 
            : public LogRecordsDispatcher
        {
            K_FORCE_SHARED(SerialLogRecordsDispatcher)

        public:

            static LogRecordsDispatcher::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ IOperationProcessor & processor,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ KAllocator & allocator);

        protected:

            ktl::Awaitable<bool> ProcessLoggedRecords() override;

        private:

            SerialLogRecordsDispatcher(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ IOperationProcessor & processor,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);
        };
    }
}
