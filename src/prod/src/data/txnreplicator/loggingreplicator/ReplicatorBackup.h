// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        class ReplicatorBackup final
        {
        public:
            static ReplicatorBackup Invalid();

        public: // Properties
            __declspec(property(get = get_LogCount)) std::uint32_t LogCount;
            std::uint32_t get_LogCount() const;

            __declspec(property(get = get_AccumulatedLogSizeInKB)) std::int64_t AccumulatedLogSizeInKB;
            std::int64_t get_AccumulatedLogSizeInKB() const;

            __declspec(property(get = get_AccumulatedLogSizeInMB)) std::int64_t AccumulatedLogSizeInMB;
            std::int64_t get_AccumulatedLogSizeInMB() const;

            __declspec(property(get = get_EpochOfFirstBackedUpLogRecord)) FABRIC_EPOCH EpochOfFirstBackedUpLogRecord;
            FABRIC_EPOCH get_EpochOfFirstBackedUpLogRecord() const;

            __declspec(property(get = get_LsnOfFirstLogicalLogRecord)) FABRIC_SEQUENCE_NUMBER LsnOfFirstLogicalLogRecord;
            FABRIC_SEQUENCE_NUMBER get_LsnOfFirstLogicalLogRecord() const;

            __declspec(property(get = get_EpochOfHighestBackedUpLogRecord)) FABRIC_EPOCH EpochOfHighestBackedUpLogRecord;
            FABRIC_EPOCH get_EpochOfHighestBackedUpLogRecord() const;

            __declspec(property(get = get_LsnOfHighestBackedUpLogRecord)) FABRIC_SEQUENCE_NUMBER LsnOfHighestBackedUpLogRecord;
            FABRIC_SEQUENCE_NUMBER get_LsnOfHighestBackedUpLogRecord() const;

        public:
            // Invalid constructor
            ReplicatorBackup();

            ReplicatorBackup(
                /* [in] */ std::uint32_t logCount,
                /* [in] */ std::int64_t logSize,
                /* [in] */ std::int64_t accumulatedLogSize,
                /* [in] */ FABRIC_EPOCH epochOfFirstLogicalLogRecord,
                /* [in] */ FABRIC_SEQUENCE_NUMBER lsnOfFirstLogicalLogRecord,
                /* [in] */ FABRIC_EPOCH epochOfHighestBackedUpLogRecord,
                /* [in] */ FABRIC_SEQUENCE_NUMBER lsnOfHighestBackedUpLogRecord);

            ReplicatorBackup & operator=(
                /* [in] */ ReplicatorBackup const & other);

        private:
            static std::int64_t InvalidLogSize;
            static std::int64_t InvalidDataLossNumber;
            static std::int64_t InvalidConfigurationNumber;

        private:
            std::uint32_t logCount_;
            std::int64_t logSize_;
            std::int64_t accumulatedLogSize_;

            FABRIC_EPOCH epochOfFirstLogicalLogRecord_;
            FABRIC_SEQUENCE_NUMBER lsnOfFirstLogicalLogRecord_;
            FABRIC_EPOCH epochOfHighestBackedUpLogRecord_;
            FABRIC_SEQUENCE_NUMBER lsnOfHighestBackedUpLogRecord_;
        };
    }

}
