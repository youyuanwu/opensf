// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Data
{
    namespace LoggingReplicator
    {
        // Used to populate trace message during ProcessFlushedRecordsCallback
        class FlushedRecordInfo
        {
            DENY_COPY(FlushedRecordInfo);

        public:
            FlushedRecordInfo(FlushedRecordInfo && other);
            FlushedRecordInfo(
                /* [in] */ LogRecordLib::LogRecordType::Enum const & recordType,
                /* [in] */ FABRIC_SEQUENCE_NUMBER LSN,
                /* [in] */ FABRIC_SEQUENCE_NUMBER PSN,
                /* [in] */ std::uint64_t recordPosition);

            // Update the element value
            void Update(
                /* [in] */ LogRecordLib::LogRecordType::Enum const & recordType,
                /* [in] */ FABRIC_SEQUENCE_NUMBER LSN,
                /* [in] */ FABRIC_SEQUENCE_NUMBER PSN,
                /* [in] */ std::uint64_t recordPosition);

            // Reset the element value
            void Reset();

            void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
            void WriteToEtw(std::uint16_t contextSequenceId) const;

        private:
            LogRecordLib::LogRecordType::Enum recordType_;
            FABRIC_SEQUENCE_NUMBER lsn_;
            FABRIC_SEQUENCE_NUMBER psn_;
            std::uint64_t recordPosition_;
        };
    } // end namespace LoggingReplicator
} // end namespace Data
