// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class Constants
        {
        public:

            static std::uint32_t const InvalidRecordLength;
            static std::uint64_t const InvalidRecordPosition;
            static std::uint64_t const InvalidPhysicalRecordOffset;
            static std::uint64_t const InvalidLogicalRecordOffset;
            static std::uint64_t const NumberLogRecordTypes;
            static std::int64_t const InvalidLsn;
            static std::int64_t const InvalidPsn;
            static std::int64_t const OneLsn;
            static std::int64_t const ZeroLsn;
            static std::int64_t const MaxLsn;
            static std::int64_t const InvalidReplicaId;
            static std::int64_t const UniversalReplicaId;
            static std::int64_t const NullOperationDataCode;
            static std::uint32_t const KGuid_KString_Length;
            static std::uint32_t const LogReaderNameMaxLength = 128;
            static std::wstring const Constants::StartingJSON;
            static std::wstring const Constants::CloseJSON;
            static std::wstring const Constants::Quote;
            static std::wstring const Constants::DivisionJSON;
            static std::wstring const Constants::DivisionBoolJSON;
            static std::wstring const Constants::EndlJSON;
            static std::wstring const Constants::CompEndlJSON;
            static const Common::StringLiteral SFLogSuffix;
            static const Common::StringLiteral Test_EmptyString;
            static opensf::utf16::code_unit const* const LogPathPrefix;
            static const std::wstring Test_Ktl_LoggingEngine;
            static const std::wstring Test_File_LoggingEngine;
            static const std::wstring SerialDispatchingMode;
            static const std::uint32_t PhysicalLogWriterMovingAverageHistory;
            static std::int64_t const PhysicalLogWriterSlowFlushDurationInMs;
            static std::int64_t const ProgressVectorMaxStringSizeInKb;
            static const std::wstring SlowPhysicalLogWriteOperationName;
            static const std::wstring SlowPhysicalLogReadOperationName;
            static std::int64_t const BytesInKBytes;
            static const std::wstring FabricHostApplicationDirectory;
        };
    }
}
