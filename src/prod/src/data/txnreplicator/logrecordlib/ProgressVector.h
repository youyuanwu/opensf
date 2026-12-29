// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class ProgressVector final 
            : public KObject<ProgressVector>
            , public KShared<ProgressVector>
        {
            K_FORCE_SHARED(ProgressVector)

        public:

            static ProgressVector::SPtr Create(KAllocator & allocator);

            static ProgressVector::SPtr CreateZeroProgressVector(KAllocator & allocator);
            
            // Copies the contents of the progress vector parameter into a new object and returns that
            static ProgressVector::SPtr Clone(
                ProgressVector & progressVector,
                std::uint32_t progressVectorMaxEntries,
                TxnReplicator::Epoch const & highestBackedUpEpoch,
                TxnReplicator::Epoch const & headEpoch,
                KAllocator & allocator);

            static CopyModeResult FindCopyMode(
                CopyContextParameters const & sourceParameters,
                CopyContextParameters const & targetParameters,
                std::int64_t lastRecoveredAtomicRedoOperationLsnAtTarget);

            static SharedProgressVectorEntry FindSharedVector(
                ProgressVector & sourceProgressVector,
                ProgressVector & targetProgressVector);

            __declspec(property(get = get_Length)) std::uint32_t Length;
            std::uint32_t get_Length() const
            {
                return vectors_.Count();
            }

            __declspec(property(get = get_ByteCount)) std::uint32_t ByteCount;
            std::uint32_t get_ByteCount() const
            {
                return sizeof(std::uint32_t) + vectors_.Count() * ProgressVectorEntry::SerializedByteCount;
            }

            __declspec(property(get = get_LastProgressVectorEntry)) ProgressVectorEntry & LastProgressVectorEntry;
            ProgressVectorEntry const & get_LastProgressVectorEntry() const
            {
                ASSERT_IFNOT(vectors_.Count() > 0, "No progress vector entries");

                return vectors_[vectors_.Count() - 1];
            }

            __declspec(property(get = get_ProgressVectorMaxEntries)) std::uint32_t & ProgressVectorMaxEntries;
            std::uint32_t get_ProgressVectorMaxEntries() const
            {
                return progressVectorMaxEntries_;
            }

            void Test_SetProgressVectorMaxEntries(std::uint32_t progressVectorMaxEntries);

            bool Equals(ProgressVector & other) const;

            // TODO: Remove STL later
            std::wstring ToString() const;

            std::wstring ToString(
                std::int64_t maxVectorStringLengthInKb) const;

            std::wstring ToString(
                std::uint32_t startingIndex,
                std::int64_t maxVectorStringLengthInKb) const;

            void Read(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead);

            void Write(Utilities::BinaryWriter & binaryWriter);

            void Append(ProgressVectorEntry const & progressVectorEntry);

            bool Insert(ProgressVectorEntry const & progressVectorEntry);

            ProgressVectorEntry Find(TxnReplicator::Epoch const & epoch) const;

            TxnReplicator::Epoch FindEpoch(std::int64_t lsn) const;

            void TruncateTail(ProgressVectorEntry const & lastProgressVectorEntry);

            void TrimProgressVectorIfNeeded(
                TxnReplicator::Epoch const & highestBackedUpEpoch,
                TxnReplicator::Epoch const & headEpoch);

        private:

            static CopyModeResult FindCopyModePrivate(
                CopyContextParameters const & sourceParameters,
                CopyContextParameters const & targetParameters,
                std::int64_t lastRecoveredAtomicRedoOperationLsnAtTarget);

            static bool DecrementIndexUntilLeq(
                std::uint32_t & index,
                ProgressVector const & vector,
                ProgressVectorEntry const & comparand);

            static ProgressVectorEntry DecrementIndexUntilLsnIsEqual(
                std::uint32_t & index,
                ProgressVector const & vector,
                std::int64_t lsn);

            static bool IsBrandNewReplica(CopyContextParameters const & copyContextParameters);

            static bool ValidateIfDebugEnabled(
                bool condition,
                std::string const & msg);

            KArray<ProgressVectorEntry> vectors_;
            std::uint32_t progressVectorMaxEntries_;
        };
    }
}
