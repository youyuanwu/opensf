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
        // API's that are only needed to read the log without any write functions
        // Its used for tools to read and deserialize log records
        //
        struct ILogManagerReadOnly
        {
            K_SHARED_INTERFACE(ILogManagerReadOnly);

        public:
            __declspec(property(get = get_CurrentLogTailRecord)) LogRecord::SPtr CurrentLogTailRecord;
            virtual LogRecord::SPtr get_CurrentLogTailRecord() const = 0;

            __declspec(property(get = get_InvalidLogRecords)) InvalidLogRecords::SPtr InvalidLogRecords;
            virtual InvalidLogRecords::SPtr get_InvalidLogRecords() const = 0;

            virtual KSharedPtr<IPhysicalLogReader> GetPhysicalLogReader(
                /* [in] */ std::uint64_t startingRecordPosition,
                /* [in] */ std::uint64_t endingRecordPosition,
                /* [in] */ std::int64_t startingLsn,
                /* [in] */ KStringView const & readerName,
                /* [in] */ LogReaderType::Enum readerType) = 0;

            virtual Data::Log::ILogicalLogReadStream::SPtr CreateReaderStream() = 0;

            virtual void SetSequentialAccessReadSize(
                /* [in] */ Data::Log::ILogicalLogReadStream & readStream,
                /* [in] */ std::int64_t sequentialReadSize) = 0;

            virtual bool AddLogReader(
                /* [in] */ std::int64_t startingLsn,
                /* [in] */ std::uint64_t startingRecordPosition,
                /* [in] */ std::uint64_t endingRecordPosition,
                /* [in] */ KStringView const & readerName,
                /* [in] */ LogReaderType::Enum readerType) = 0;

            virtual void RemoveLogReader(/* [in] */ std::uint64_t startingRecordPosition) = 0;
        };
    }
}
