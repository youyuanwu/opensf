// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        //
        // A unit of write - Has an array of log records that got 'Logged' to the disk
        // The LogException property indicates if the write failed due to an exception
        //
        class LoggedRecords final 
            : public KObject<LoggedRecords>
            , public KShared<LoggedRecords>
        {
            K_FORCE_SHARED(LoggedRecords)

        public:

            static LoggedRecords::SPtr Create(
                LogRecordLib::LogRecord & record,
                ktl::StatusCode logError,
                KAllocator & allocator);

            static LoggedRecords::SPtr Create(
                KArray<LogRecordLib::LogRecord::SPtr> const & records,
                KAllocator & allocator);

            static LoggedRecords::CSPtr Create(
                KArray<LogRecordLib::LogRecord::SPtr> const & records,
                ktl::StatusCode logError,
                KAllocator & allocator);

            __declspec(property(get = get_Count)) std::uint32_t Count;
            std::uint32_t get_Count() const
            {
                return records_.Count();
            }

            __declspec(property(get = get_LogError)) ktl::StatusCode LogError;
            ktl::StatusCode get_LogError() const
            {
                return logError_;
            }

            LogRecordLib::LogRecord::SPtr operator[](std::uint32_t i) const
            {
                return records_[i];
            }

            void Add(LoggedRecords const & records);

            void Clear();

        private:

            LoggedRecords(
                LogRecordLib::LogRecord & record,
                ktl::StatusCode logError);

            LoggedRecords(KArray<LogRecordLib::LogRecord::SPtr> const & records);

            LoggedRecords(
                KArray<LogRecordLib::LogRecord::SPtr> const & records,
                ktl::StatusCode logError);

            ktl::StatusCode const logError_;
            KArray<LogRecordLib::LogRecord::SPtr> records_;
        };
    }
}
