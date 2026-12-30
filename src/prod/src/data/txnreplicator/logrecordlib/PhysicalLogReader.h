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
                /* [in] */ ILogManagerReadOnly & logManager,
                /* [in] */ std::uint64_t startingRecordPosition,
                /* [in] */ std::uint64_t endingRecordPosition,
                /* [in] */ std::int64_t startLsn,
                /* [in] */ KStringView const & readerName,
                /* [in] */ LogReaderType::Enum readerType,
                /* [in] */ KAllocator & allocator);
 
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
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KStringView const & readerName,
                /* [in] */ LogReaderType::Enum readerType,
                /* [in] */ std::int64_t readAheadCacheSizeBytes,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig) override;
        
        protected:

            PhysicalLogReader(/* [in] */ ILogManagerReadOnly & logManager);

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
                /* [in] */ ILogManagerReadOnly & logManager,
                /* [in] */ std::uint64_t startingRecordPosition,
                /* [in] */ std::uint64_t endingRecordPosition,
                /* [in] */ std::int64_t startLsn,
                /* [in] */ KStringView const & readerName,
                /* [in] */ LogReaderType::Enum readerType);
        };
    }
}
