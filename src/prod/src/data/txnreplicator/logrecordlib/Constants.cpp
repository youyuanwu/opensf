// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "RecordTypes.h"

import std;
import opensf.common.tracing;

using std::wstring;

using namespace ktl;
using namespace Data::LogRecordLib;
using namespace TxnReplicator;

std::uint32_t const Constants::InvalidRecordLength = UINT32_MAX;
std::uint64_t const Constants::InvalidRecordPosition = UINT64_MAX;
std::uint64_t const Constants::InvalidPhysicalRecordOffset = UINT64_MAX;
std::uint64_t const Constants::InvalidLogicalRecordOffset = UINT64_MAX;
std::uint64_t const Constants::NumberLogRecordTypes = 14;
std::int64_t const Constants::InvalidLsn = -1;
std::int64_t const Constants::MaxLsn = INT64_MAX;
std::int64_t const Constants::InvalidPsn = -1;
std::int64_t const Constants::OneLsn = 1;
std::int64_t const Constants::ZeroLsn = 0;
std::int64_t const Constants::InvalidReplicaId = -1;
std::int64_t const Constants::UniversalReplicaId = 0;
std::int64_t const Constants::NullOperationDataCode = -1;
std::int64_t const Constants::PhysicalLogWriterSlowFlushDurationInMs = 3000;
std::int64_t const Constants::ProgressVectorMaxStringSizeInKb = 60;

wstring const Constants::StartingJSON = L"{\n";
wstring const Constants::Quote = L"\"";
wstring const Constants::DivisionJSON = L"\" : \"";
wstring const Constants::DivisionBoolJSON = L"\" : ";
wstring const Constants::EndlJSON = L"\",\n\"";
wstring const Constants::CompEndlJSON = L",\n\"";
wstring const Constants::CloseJSON = L"\n}";

std::uint32_t const Constants::KGuid_KString_Length = 40;

Common::StringLiteral const Constants::SFLogSuffix(".SFLog");
Common::StringLiteral const Constants::Test_EmptyString("");

#if !defined(PLATFORM_UNIX) 
opensf::utf16::code_unit const* const Constants::LogPathPrefix = L"\\??\\";
#else
opensf::utf16::code_unit const* const Constants::LogPathPrefix = L"";
#endif

std::wstring const Constants::Test_Ktl_LoggingEngine(L"ktl");
std::wstring const Constants::Test_File_LoggingEngine(L"file");
std::wstring const Constants::SerialDispatchingMode(L"serial");

std::uint32_t const Constants::PhysicalLogWriterMovingAverageHistory = 10;

std::wstring const Constants::SlowPhysicalLogWriteOperationName = L"Log Write I/O";
std::wstring const Constants::SlowPhysicalLogReadOperationName = L"Log Read I/O";
std::int64_t const Constants::BytesInKBytes = 1024;

std::wstring const Constants::FabricHostApplicationDirectory = L"Fabric_Folder_Application_OnHost";
