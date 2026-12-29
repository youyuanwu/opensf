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
                Utilities::PartitionedReplicaId const & traceId,
                IOperationProcessor & processor,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                KAllocator & allocator);

        protected:

            ktl::Awaitable<bool> ProcessLoggedRecords() override;

        private:

            SerialLogRecordsDispatcher(
                Utilities::PartitionedReplicaId const & traceId,
                IOperationProcessor & processor,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);
        };
    }
}
