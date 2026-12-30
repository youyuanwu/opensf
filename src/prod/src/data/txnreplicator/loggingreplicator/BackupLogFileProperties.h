// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        class BackupLogFileProperties final
            : public Utilities::FileProperties
        {
            K_FORCE_SHARED(BackupLogFileProperties)

        public: // Static functions.
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result) noexcept;

        public: // Properties.
            __declspec(property(get = get_Count, put = put_Count)) std::uint32_t Count;
            std::uint32_t BackupLogFileProperties::get_Count() const;
            void BackupLogFileProperties::put_Count(/* [in] */ std::uint32_t count);

            __declspec(property(get = get_IndexingRecordEpoch, put = put_IndexingRecordEpoch)) TxnReplicator::Epoch IndexingRecordEpoch;
            TxnReplicator::Epoch BackupLogFileProperties::get_IndexingRecordEpoch() const;
            void BackupLogFileProperties::put_IndexingRecordEpoch(/* [in] */ TxnReplicator::Epoch epoch);

            __declspec(property(get = get_IndexingRecordLSN, put = put_IndexingRecordLSN)) FABRIC_SEQUENCE_NUMBER IndexingRecordLSN;
            FABRIC_SEQUENCE_NUMBER BackupLogFileProperties::get_IndexingRecordLSN() const;
            void BackupLogFileProperties::put_IndexingRecordLSN(/* [in] */ FABRIC_SEQUENCE_NUMBER LSN);

            __declspec(property(get = get_LastBackedUpEpoch, put = put_LastBackedUpEpoch)) TxnReplicator::Epoch LastBackedUpEpoch;
            TxnReplicator::Epoch BackupLogFileProperties::get_LastBackedUpEpoch() const;
            void BackupLogFileProperties::put_LastBackedUpEpoch(/* [in] */ TxnReplicator::Epoch epoch);

            __declspec(property(get = get_LastBackedUpLSN, put = put_LastBackedUpLSN)) FABRIC_SEQUENCE_NUMBER LastBackedUpLSN;
            FABRIC_SEQUENCE_NUMBER BackupLogFileProperties::get_LastBackedUpLSN() const;
            void BackupLogFileProperties::put_LastBackedUpLSN(/* [in] */ FABRIC_SEQUENCE_NUMBER LSN);

            __declspec(property(get = get_RecordsHandle, put = put_RecordsHandle)) Utilities::BlockHandle::SPtr RecordsHandle;
            Utilities::BlockHandle::SPtr BackupLogFileProperties::get_RecordsHandle() const;
            void BackupLogFileProperties::put_RecordsHandle(/* [in] */ Utilities::BlockHandle & blocksHandle);

        public: // Override FileProperties virtual functions.
            // Writes all the properties into the target writer.
            void Write(/* [in] */ Utilities::BinaryWriter & writer) override;

            // Reads property if known. Unknown properties are skipped.
            void ReadProperty(
                /* [in] */ Utilities::BinaryReader & reader,
                /* [in] */ KStringView const & property,
                /* [in] */ std::uint32_t valueSize) override;

        private: // Keys for the properties
            const KStringView CountPropertyName = L"count";
            const KStringView IndexingRecordEpochPropertyName = L"indexepoch";
            const KStringView IndexingRecordLsnPropertyName = L"indexlsn";
            const KStringView LastBackedUpEpochPropertyName = L"backupepoch";
            const KStringView LastBackedUpLsnPropertyName = L"backuplsn";
            const KStringView RecordsHandlePropertyName = L"records";

        private:
            // The number of log records.
            std::uint32_t count_ = 0;

            // The logical sequence number of the first record in the backup log.
            TxnReplicator::Epoch indexingRecordEpoch_ = TxnReplicator::Epoch::InvalidEpoch();

            // The Epoch of the last record in the backup log.
            FABRIC_SEQUENCE_NUMBER indexingRecordLSN_ = FABRIC_INVALID_SEQUENCE_NUMBER;

            // The Epoch of the last record in the backup log.
            TxnReplicator::Epoch lastBackedUpEpoch_ = TxnReplicator::Epoch::InvalidEpoch();

            // The logical sequence number of the last record in the backup log.
            FABRIC_SEQUENCE_NUMBER lastBackedUpLSN_ = FABRIC_INVALID_SEQUENCE_NUMBER;

            // Values for the properties
            Utilities::ThreadSafeSPtrCache<Utilities::BlockHandle> recordsHandle_;
        };
    }
}
