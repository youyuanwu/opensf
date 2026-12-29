// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <kstatus.h>
#include <opensf/utf16_types.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

using CountedString = opensf::utf16::counted_string;
static_assert(std::is_standard_layout_v<CountedString> && std::is_trivially_copyable_v<CountedString>);
static_assert(sizeof(CountedString) == 16 && alignof(CountedString) == 8);
static_assert(offsetof(CountedString, Length) == 0 && offsetof(CountedString, MaximumLength) == 2);
static_assert(offsetof(CountedString, Buffer) == 8);
static_assert(std::is_same_v<decltype(CountedString::Buffer), wchar_t*>);

static_assert(std::is_same_v<ktl::StatusCode, int> && sizeof(ktl::StatusCode) == 4);

// Compare against the original SF encodings independently of KtlStatus.def.
constexpr bool matches(ktl::StatusCode code, std::uint32_t bits)
{
    return static_cast<std::uint32_t>(code) == bits &&
           ktl::status::succeeded(code) == (bits < 0x80000000u) &&
           ktl::status::is_error(code) == (bits >= 0xc0000000u);
}

static_assert(matches(STATUS_SUCCESS, 0x00000000u));
static_assert(matches(STATUS_ABANDONED, 0x00000080u));
static_assert(matches(STATUS_ALERTED, 0x00000101u));
static_assert(matches(STATUS_TIMEOUT, 0x00000102u));
static_assert(matches(STATUS_PENDING, 0x00000103u));
static_assert(matches(STATUS_MORE_ENTRIES, 0x00000105u));
static_assert(matches(STATUS_BUFFER_ALL_ZEROS, 0x00000117u));
static_assert(matches(STATUS_OBJECT_NAME_EXISTS, 0x40000000u));
static_assert(matches(STATUS_BUFFER_OVERFLOW, 0x80000005u));
static_assert(matches(STATUS_NO_MORE_FILES, 0x80000006u));
static_assert(matches(STATUS_NO_MORE_ENTRIES, 0x8000001Au));
static_assert(matches(STATUS_END_OF_MEDIA, 0x8000001Eu));
static_assert(matches(STATUS_NO_DATA_DETECTED, 0x80000022u));
static_assert(matches(STATUS_UNSUCCESSFUL, 0xC0000001u));
static_assert(matches(STATUS_NOT_IMPLEMENTED, 0xC0000002u));
static_assert(matches(STATUS_INVALID_INFO_CLASS, 0xC0000003u));
static_assert(matches(STATUS_INFO_LENGTH_MISMATCH, 0xC0000004u));
static_assert(matches(STATUS_ACCESS_VIOLATION, 0xC0000005u));
static_assert(matches(STATUS_INVALID_HANDLE, 0xC0000008u));
static_assert(matches(STATUS_INVALID_PARAMETER, 0xC000000Du));
static_assert(matches(STATUS_NO_SUCH_DEVICE, 0xC000000Eu));
static_assert(matches(STATUS_NO_SUCH_FILE, 0xC000000Fu));
static_assert(matches(STATUS_INVALID_DEVICE_REQUEST, 0xC0000010u));
static_assert(matches(STATUS_END_OF_FILE, 0xC0000011u));
static_assert(matches(STATUS_NONEXISTENT_SECTOR, 0xC0000015u));
static_assert(matches(STATUS_MORE_PROCESSING_REQUIRED, 0xC0000016u));
static_assert(matches(STATUS_NO_MEMORY, 0xC0000017u));
static_assert(matches(STATUS_INVALID_LOCK_SEQUENCE, 0xC000001Eu));
static_assert(matches(STATUS_ACCESS_DENIED, 0xC0000022u));
static_assert(matches(STATUS_BUFFER_TOO_SMALL, 0xC0000023u));
static_assert(matches(STATUS_OBJECT_TYPE_MISMATCH, 0xC0000024u));
static_assert(matches(STATUS_OBJECT_NAME_INVALID, 0xC0000033u));
static_assert(matches(STATUS_OBJECT_NAME_NOT_FOUND, 0xC0000034u));
static_assert(matches(STATUS_OBJECT_NAME_COLLISION, 0xC0000035u));
static_assert(matches(STATUS_OBJECT_PATH_INVALID, 0xC0000039u));
static_assert(matches(STATUS_OBJECT_PATH_NOT_FOUND, 0xC000003Au));
static_assert(matches(STATUS_OBJECT_PATH_SYNTAX_BAD, 0xC000003Bu));
static_assert(matches(STATUS_DATA_ERROR, 0xC000003Eu));
static_assert(matches(STATUS_CRC_ERROR, 0xC000003Fu));
static_assert(matches(STATUS_SHARING_VIOLATION, 0xC0000043u));
static_assert(matches(STATUS_QUOTA_EXCEEDED, 0xC0000044u));
static_assert(matches(STATUS_DELETE_PENDING, 0xC0000056u));
static_assert(matches(STATUS_REVISION_MISMATCH, 0xC0000059u));
static_assert(matches(STATUS_PRIVILEGE_NOT_HELD, 0xC0000061u));
static_assert(matches(STATUS_DISK_FULL, 0xC000007Fu));
static_assert(matches(STATUS_ARRAY_BOUNDS_EXCEEDED, 0xC000008Cu));
static_assert(matches(STATUS_INTEGER_OVERFLOW, 0xC0000095u));
static_assert(matches(STATUS_FILE_INVALID, 0xC0000098u));
static_assert(matches(STATUS_INSUFFICIENT_RESOURCES, 0xC000009Au));
static_assert(matches(STATUS_WORKING_SET_QUOTA, 0xC00000A1u));
static_assert(matches(STATUS_INVALID_PIPE_STATE, 0xC00000ADu));
static_assert(matches(STATUS_PIPE_BUSY, 0xC00000AEu));
static_assert(matches(STATUS_PIPE_DISCONNECTED, 0xC00000B0u));
static_assert(matches(STATUS_PIPE_CONNECTED, 0xC00000B2u));
static_assert(matches(STATUS_PIPE_LISTENING, 0xC00000B3u));
static_assert(matches(STATUS_IO_TIMEOUT, 0xC00000B5u));
static_assert(matches(STATUS_FILE_FORCED_CLOSED, 0xC00000B6u));
static_assert(matches(STATUS_FILE_IS_A_DIRECTORY, 0xC00000BAu));
static_assert(matches(STATUS_NOT_SUPPORTED, 0xC00000BBu));
static_assert(matches(STATUS_PIPE_EMPTY, 0xC00000D9u));
static_assert(matches(STATUS_INTERNAL_DB_CORRUPTION, 0xC00000E4u));
static_assert(matches(STATUS_INTERNAL_ERROR, 0xC00000E5u));
static_assert(matches(STATUS_UNEXPECTED_IO_ERROR, 0xC00000E9u));
static_assert(matches(STATUS_INVALID_PARAMETER_1, 0xC00000EFu));
static_assert(matches(STATUS_INVALID_PARAMETER_2, 0xC00000F0u));
static_assert(matches(STATUS_INVALID_PARAMETER_3, 0xC00000F1u));
static_assert(matches(STATUS_INVALID_PARAMETER_4, 0xC00000F2u));
static_assert(matches(STATUS_INVALID_PARAMETER_5, 0xC00000F3u));
static_assert(matches(STATUS_INVALID_PARAMETER_6, 0xC00000F4u));
static_assert(matches(STATUS_INVALID_PARAMETER_7, 0xC00000F5u));
static_assert(matches(STATUS_INVALID_PARAMETER_8, 0xC00000F6u));
static_assert(matches(STATUS_INVALID_PARAMETER_9, 0xC00000F7u));
static_assert(matches(STATUS_INVALID_PARAMETER_10, 0xC00000F8u));
static_assert(matches(STATUS_INVALID_PARAMETER_11, 0xC00000F9u));
static_assert(matches(STATUS_INVALID_PARAMETER_12, 0xC00000FAu));
static_assert(matches(STATUS_DIRECTORY_NOT_EMPTY, 0xC0000101u));
static_assert(matches(STATUS_NOT_A_DIRECTORY, 0xC0000103u));
static_assert(matches(STATUS_NAME_TOO_LONG, 0xC0000106u));
static_assert(matches(STATUS_CANCELLED, 0xC0000120u));
static_assert(matches(STATUS_FILE_CLOSED, 0xC0000128u));
static_assert(matches(STATUS_OPEN_FAILED, 0xC0000136u));
static_assert(matches(STATUS_CONTROL_C_EXIT, 0xC000013Au));
static_assert(matches(STATUS_INVALID_ADDRESS, 0xC0000141u));
static_assert(matches(STATUS_PIPE_BROKEN, 0xC000014Bu));
static_assert(matches(STATUS_UNRECOGNIZED_VOLUME, 0xC000014Fu));
static_assert(matches(STATUS_DEVICE_CONFIGURATION_ERROR, 0xC0000182u));
static_assert(matches(STATUS_IO_DEVICE_ERROR, 0xC0000185u));
static_assert(matches(STATUS_INVALID_BUFFER_SIZE, 0xC0000206u));
static_assert(matches(STATUS_NOT_FOUND, 0xC0000225u));
static_assert(matches(STATUS_DUPLICATE_OBJECTID, 0xC000022Au));
static_assert(matches(STATUS_OBJECTID_EXISTS, 0xC000022Bu));
static_assert(matches(STATUS_RETRY, 0xC000022Du));
static_assert(matches(STATUS_RESOURCE_NOT_OWNED, 0xC0000264u));
static_assert(matches(STATUS_REPARSE_POINT_NOT_RESOLVED, 0xC0000280u));
static_assert(matches(STATUS_SOURCE_ELEMENT_EMPTY, 0xC0000283u));
static_assert(matches(STATUS_RANGE_NOT_FOUND, 0xC000028Cu));
static_assert(matches(STATUS_FILE_SYSTEM_LIMITATION, 0xC0000427u));
static_assert(matches(STATUS_REQUEST_OUT_OF_SEQUENCE, 0xC000042Au));
static_assert(matches(STATUS_ENCOUNTERED_WRITE_IN_PROGRESS, 0xC0000433u));
static_assert(matches(STATUS_RESOURCE_IN_USE, 0xC0000708u));
static_assert(matches(STATUS_FILE_TOO_LARGE, 0xC0000904u));
static_assert(matches(STATUS_INVALID_STATE_TRANSITION, 0xC000A003u));
static_assert(matches(RPC_NT_STRING_TOO_LONG, 0xC002002Cu));
static_assert(matches(STATUS_OBJECT_NO_LONGER_EXISTS, 0xC0190021u));
static_assert(matches(STATUS_LOG_FULL, 0xC01A001Du));

static_assert(KtlStatusCode(STATUS_SEVERITY_ERROR, FacilityLogger, 1) == K_STATUS_LOG_STRUCTURE_FAULT);
static_assert(KtlStatusFacilityCode(K_STATUS_LOG_STRUCTURE_FAULT) == FacilityLogger);
static_assert(ktl::status::succeeded(K_STATUS_NOT_STARTED));
static_assert(ktl::status::is_error(K_STATUS_SHUTDOWN_PENDING));
