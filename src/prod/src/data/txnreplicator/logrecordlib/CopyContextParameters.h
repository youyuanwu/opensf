// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class CopyContextParameters final
            : public KObject<CopyContextParameters>
        {
            K_DENY_COPY(CopyContextParameters)

        public:

            CopyContextParameters(
                /* [in] */ ProgressVector & pv,
                /* [in] */ TxnReplicator::Epoch const & logHeadEpoch,
                /* [in] */ std::int64_t logHeadLsn,
                /* [in] */ std::int64_t logTailLsn)
                : KObject()
                , progressVector_(&pv)
                , logHeadEpoch_(logHeadEpoch)
                , logHeadLsn_(logHeadLsn)
                , logTailLsn_(logTailLsn)
            {
            }

            __declspec(property(get = get_ProgressVector)) ProgressVector::SPtr ProgressVectorData;
            ProgressVector::SPtr get_ProgressVector() const
            {
                return progressVector_;
            }

            __declspec(property(get = get_LogHeadEpoch)) TxnReplicator::Epoch & LogHeadEpoch;
            TxnReplicator::Epoch const & get_LogHeadEpoch() const
            {
                return logHeadEpoch_;
            }

            __declspec(property(get = get_LogHeadLsn)) std::int64_t LogHeadLsn;
            std::int64_t get_LogHeadLsn() const
            {
                return logHeadLsn_;
            }

            __declspec(property(get = get_LogTailLsn)) std::int64_t LogTailLsn;
            std::int64_t get_LogTailLsn() const
            {
                return logTailLsn_;
            }

        private:
            
            ProgressVector::SPtr progressVector_;
            TxnReplicator::Epoch logHeadEpoch_;
            std::int64_t logHeadLsn_;
            std::int64_t logTailLsn_;
        };
    }
}
