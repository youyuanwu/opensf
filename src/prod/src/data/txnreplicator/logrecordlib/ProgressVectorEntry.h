// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class ProgressVectorEntry final 
            : public KObject<ProgressVectorEntry>
        {

        public:

            static ProgressVectorEntry const & ZeroProgressVectorEntry();

            static std::uint32_t const SerializedByteCount;

            static std::int64_t const SizeOfStringInBytes();

            ProgressVectorEntry();

            ProgressVectorEntry(ProgressVectorEntry const & other);

            ProgressVectorEntry(UpdateEpochLogRecord const & record);

            ProgressVectorEntry(
                TxnReplicator::Epoch const & epoch,
                std::int64_t lsn,
                std::int64_t primaryReplicaId,
                Common::DateTime timeStamp);

            __declspec(property(get = get_Lsn, put = set_Lsn)) std::int64_t Lsn;
            std::int64_t get_Lsn() const
            {
                return lsn_;
            }

            __declspec(property(get = get_Epoch)) TxnReplicator::Epoch & CurrentEpoch;
            TxnReplicator::Epoch const & get_Epoch() const
            {
                return epoch_;
            }

            __declspec(property(get = get_PrimaryReplicaId)) std::int64_t PrimaryReplicaId;
            std::int64_t get_PrimaryReplicaId() const
            {
                return primaryReplicaId_;
            }

            __declspec(property(get = get_TimeStamp)) Common::DateTime TimeStamp;
            Common::DateTime get_TimeStamp() const
            {
                return timeStamp_;
            }

            bool operator==(ProgressVectorEntry const & other) const;
            bool operator>(ProgressVectorEntry const & other) const;
            bool operator>=(ProgressVectorEntry const & other) const;
            bool operator!=(ProgressVectorEntry const & other) const;
            bool operator<(ProgressVectorEntry const & other) const;
            bool operator<=(ProgressVectorEntry const & other) const;

            void Read(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead);

            void Write(Utilities::BinaryWriter & binaryWriter);

            std::wstring ToString() const;

            bool IsDataLossBetween(ProgressVectorEntry const & other) const;

        private:

            static ProgressVectorEntry const ZeroProgressVectorEntry_;

            static std::int64_t SizeOfStringInBytes_;

            TxnReplicator::Epoch epoch_;
            std::int64_t lsn_;
            std::int64_t primaryReplicaId_;
            Common::DateTime timeStamp_;
        };
    }
}
