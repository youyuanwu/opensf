// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        //
        // Implementation of the IPhysicalLogReader interface
        // Primarily used during copy/backup
        //
        class PhysicalLogReader
            : public IPhysicalLogReader
            , public KObject<PhysicalLogReader>
            , public KShared<PhysicalLogReader>
        {

            K_FORCE_SHARED_WITH_INHERITANCE(PhysicalLogReader)
            K_SHARED_INTERFACE_IMP(IDisposable)
            K_SHARED_INTERFACE_IMP(IPhysicalLogReader)

        public:

             static IPhysicalLogReader::SPtr Create(
                ILogManagerReadOnly & logManager,
                std::uint64_t startingRecordPosition,
                std::uint64_t endingRecordPosition,
                std::int64_t startLsn,
                KStringView const & readerName,
                LogReaderType::Enum readerType,
                KAllocator & allocator);
 
            std::uint64_t get_StartingRecordPosition() const override
            {
                return startingRecordPosition_;
            }

            std::uint64_t get_EndingRecordPosition() const override
            {
                return endingRecordPosition_;
            }

            bool get_IsValid() const override
            {
                return isValid_;
            }

            virtual void Dispose() override;

            Utilities::IAsyncEnumerator<LogRecord::SPtr>::SPtr GetLogRecords(
                Data::Utilities::PartitionedReplicaId const & traceId,
                KStringView const & readerName,
                LogReaderType::Enum readerType,
                std::int64_t readAheadCacheSizeBytes,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig) override;
        
        protected:

            PhysicalLogReader(ILogManagerReadOnly & logManager);

            __declspec(property(get = get_IsDisposed)) bool IsDisposed;
            bool get_IsDisposed() const
            {
                return isDisposed_;
            }

            ILogManagerReadOnly::SPtr const logManager_;
            bool const isValid_;

            std::uint64_t startingRecordPosition_;
            std::uint64_t endingRecordPosition_;
            std::int64_t startLsn_;
            KLocalString<Constants::LogReaderNameMaxLength> readerName_;
            LogReaderType::Enum readerType_;

        private:
            
            // Ensures derived classes do not set this variable
            bool isDisposed_;

            PhysicalLogReader(
                ILogManagerReadOnly & logManager,
                std::uint64_t startingRecordPosition,
                std::uint64_t endingRecordPosition,
                std::int64_t startLsn,
                KStringView const & readerName,
                LogReaderType::Enum readerType);
        };
    }
}
