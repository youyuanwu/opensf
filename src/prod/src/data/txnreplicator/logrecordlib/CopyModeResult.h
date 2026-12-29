// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class CopyModeResult final 
            : public KObject<CopyModeResult>
        {

        public:

            static CopyModeResult CreateCopyNoneResult(SharedProgressVectorEntry const & sharedProgressVectorEntry);

            static CopyModeResult CreateFullCopyResult(
                SharedProgressVectorEntry const & sharedProgressVectorEntry,
                FullCopyReason::Enum fullCopyReason);

            static CopyModeResult CreatePartialCopyResult(
                SharedProgressVectorEntry const & sharedProgressVectorEntry,
                std::int64_t sourceStartingLsn,
                std::int64_t targetStartingLsn);

            static CopyModeResult CreateFalseProgressCopyResult(
                std::int64_t lastRecoveredAtomicRedoOperationLsnAtTarget,
                SharedProgressVectorEntry const & sharedProgressVectorEntry,
                std::int64_t sourceStartingLsn,
                std::int64_t targetStartingLsn);

            CopyModeResult(CopyModeResult const & other);

            __declspec(property(get = get_CopyMode)) int CopyModeEnum;
            int get_CopyMode() const
            {
                return copyMode_;
            }

            __declspec(property(get = get_FullCopyReason)) FullCopyReason::Enum FullCopyReasonEnum;
            FullCopyReason::Enum get_FullCopyReason() const
            {
                return fullCopyReason_;
            }

            __declspec(property(get = get_SharedProgressVectorEntry)) SharedProgressVectorEntry const & SharedProgressVector;
            SharedProgressVectorEntry const & get_SharedProgressVectorEntry() const
            {
                return sharedProgressVectorEntry_;
            }

            __declspec(property(get = get_SourceStartingLsn)) std::int64_t SourceStartingLsn;
            std::int64_t get_SourceStartingLsn() const
            {
                return sourceStartingLsn_;
            }

            __declspec(property(get = get_TargetStartingLsn)) std::int64_t TargetStartingLsn;
            std::int64_t get_TargetStartingLsn() const
            {
                return targetStartingLsn_;
            }

        private:

            CopyModeResult();

            CopyModeResult(
                int copyMode,
                FullCopyReason::Enum fullCopyReason,
                SharedProgressVectorEntry const & sharedProgressVectorEntry,
                std::int64_t sourceStartingLsn,
                std::int64_t targetStartingLsn);

            int const copyMode_;
            FullCopyReason::Enum const fullCopyReason_;
            SharedProgressVectorEntry const sharedProgressVectorEntry_;
            std::int64_t const sourceStartingLsn_;
            std::int64_t const targetStartingLsn_;
        };
    }
}
