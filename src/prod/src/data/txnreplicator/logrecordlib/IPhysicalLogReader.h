// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        struct IPhysicalLogReader
            : Utilities::IDisposable
        {
            K_SHARED_INTERFACE(IPhysicalLogReader)

        public:

            __declspec(property(get = get_StartingRecordPosition)) std::uint64_t StartingRecordPosition;
            virtual std::uint64_t get_StartingRecordPosition() const = 0;

            __declspec(property(get = get_EndingRecordPosition)) std::uint64_t EndingRecordPosition;
            virtual std::uint64_t get_EndingRecordPosition() const = 0;

            __declspec(property(get = get_IsValid)) bool IsValid;
            virtual bool get_IsValid() const = 0;

            virtual Utilities::IAsyncEnumerator<LogRecord::SPtr>::SPtr GetLogRecords(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KStringView const & readerName,
                /* [in] */ LogReaderType::Enum readerType,
                /* [in] */ std::int64_t readAheadCacheSizeBytes,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig) = 0;
        };
    }
}
