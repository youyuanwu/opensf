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

            static ProgressVector::SPtr Create(/* [in] */ KAllocator & allocator);

            static ProgressVector::SPtr CreateZeroProgressVector(/* [in] */ KAllocator & allocator);
            
            // Copies the contents of the progress vector parameter into a new object and returns that
            static ProgressVector::SPtr Clone(
                /* [in] */ ProgressVector & progressVector,
                /* [in] */ std::uint32_t progressVectorMaxEntries,
                /* [in] */ TxnReplicator::Epoch const & highestBackedUpEpoch,
                /* [in] */ TxnReplicator::Epoch const & headEpoch,
                /* [in] */ KAllocator & allocator);

            static CopyModeResult FindCopyMode(
                /* [in] */ CopyContextParameters const & sourceParameters,
                /* [in] */ CopyContextParameters const & targetParameters,
                /* [in] */ std::int64_t lastRecoveredAtomicRedoOperationLsnAtTarget);

            static SharedProgressVectorEntry FindSharedVector(
                /* [in] */ ProgressVector & sourceProgressVector,
                /* [in] */ ProgressVector & targetProgressVector);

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

            void Test_SetProgressVectorMaxEntries(/* [in] */ std::uint32_t progressVectorMaxEntries);

            bool Equals(/* [in] */ ProgressVector & other) const;

            // TODO: Remove STL later
            std::wstring ToString() const;

            std::wstring ToString(
                /* [in] */ std::int64_t maxVectorStringLengthInKb) const;

            std::wstring ToString(
                /* [in] */ std::uint32_t startingIndex,
                /* [in] */ std::int64_t maxVectorStringLengthInKb) const;

            void Read(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead);

            void Write(/* [in] */ Utilities::BinaryWriter & binaryWriter);

            void Append(/* [in] */ ProgressVectorEntry const & progressVectorEntry);

            bool Insert(/* [in] */ ProgressVectorEntry const & progressVectorEntry);

            ProgressVectorEntry Find(/* [in] */ TxnReplicator::Epoch const & epoch) const;

            TxnReplicator::Epoch FindEpoch(/* [in] */ std::int64_t lsn) const;

            void TruncateTail(/* [in] */ ProgressVectorEntry const & lastProgressVectorEntry);

            void TrimProgressVectorIfNeeded(
                /* [in] */ TxnReplicator::Epoch const & highestBackedUpEpoch,
                /* [in] */ TxnReplicator::Epoch const & headEpoch);

        private:

            static CopyModeResult FindCopyModePrivate(
                /* [in] */ CopyContextParameters const & sourceParameters,
                /* [in] */ CopyContextParameters const & targetParameters,
                /* [in] */ std::int64_t lastRecoveredAtomicRedoOperationLsnAtTarget);

            static bool DecrementIndexUntilLeq(
                /* [in][out] */ std::uint32_t & index,
                /* [in] */ ProgressVector const & vector,
                /* [in] */ ProgressVectorEntry const & comparand);

            static ProgressVectorEntry DecrementIndexUntilLsnIsEqual(
                /* [in][out] */ std::uint32_t & index,
                /* [in] */ ProgressVector const & vector,
                /* [in] */ std::int64_t lsn);

            static bool IsBrandNewReplica(CopyContextParameters const & copyContextParameters);

            static bool ValidateIfDebugEnabled(
                /* [in] */ bool condition,
                /* [in] */ std::string const & msg);

            KArray<ProgressVectorEntry> vectors_;
            std::uint32_t progressVectorMaxEntries_;
        };
    }
}
