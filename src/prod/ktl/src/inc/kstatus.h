/*--

 Copyright (C) 1989-2005 Microsoft Corporation

 Module Name:

   kstatus.h

 Abstract:

   This module contains the specific error codes and messages returned
   by KTL modules

 Author:

   Alan Warwick (AlanWar)   21-Aug-2014

 Environment:

   User and Kernel modes

 Notes:

 --*/

#pragma once

#include "KtlStatus.h"

// Existing SF sources use the unqualified names. Explicit SDK consumers may
// already have the C macros; native KTL uses only ktl::status.
#ifndef STATUS_SUCCESS
#define KTL_STATUS(name, legacy, bits) inline constexpr auto legacy = ktl::status::name;
#include "KtlStatus.def"
#undef KTL_STATUS
#endif

//
// Facility codes.  Define KTL to be Facility 0xFF.  Other components that use KTL will use other facility codes.
//

const std::uint16_t FacilityKtl = 0xFF;
const std::uint16_t FacilityLogger = 0xFC;
const std::uint16_t FacilityBtree = 0xBB;

//
// KTL customer statuses use the SF severity and facility bit layout.
//

constexpr ktl::StatusCode KtlStatusCode(std::uint32_t severity, std::uint32_t facility, std::uint32_t code) noexcept
{
    return static_cast<ktl::StatusCode>((severity << 30) | (1u << 29) | (facility << 16) | code);
}

//
// Extract the 12-bit facility, excluding the customer and severity flags.
//

constexpr std::uint32_t KtlStatusFacilityCode(ktl::StatusCode status) noexcept
{
    return (static_cast<std::uint32_t>(status) >> 16) & 0x0fff;
}

/***************************************************************************/
/*                   NTSTATUS codes for KTL                                */
/***************************************************************************/
//
//  Values are 32 bit values laid out as follows:
//
//   3 3 2 2 2 2 2 2 2 2 2 2 1 1 1 1 1 1 1 1 1 1
//   1 0 9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0
//  +---+-+-+-----------------------+-------------------------------+
//  |Sev|C|R|     Facility          |               Code            |
//  +---+-+-+-----------------------+-------------------------------+
//
//  where
//
//      Sev - is the severity code
//
//          00 - Success
//          01 - Informational
//          10 - Warning
//          11 - Error
//
//      C - is the Customer code flag
//
//      R - is a reserved bit
//
//      Facility - is the facility code
//
//      Code - is the facility's status code
//
//
// Define the facility codes
//
#define FACILITY_LOGGER                  0xFC
#define FACILITY_KTL                     0xFF
#define FACILITY_BTREE                   0xBB


//
// Define the severity codes
//
#ifndef STATUS_SEVERITY_WARNING
inline constexpr int STATUS_SEVERITY_WARNING = 2;
inline constexpr int STATUS_SEVERITY_SUCCESS = 0;
inline constexpr int STATUS_SEVERITY_INFORMATIONAL = 1;
inline constexpr int STATUS_SEVERITY_ERROR = 3;
#endif


//
// MessageId: K_STATUS_NOT_STARTED
//
// MessageText:
//
// The Async has not started.
//
inline constexpr auto K_STATUS_NOT_STARTED = static_cast<ktl::StatusCode>(0x20FF0001u);

//
// MessageId: K_STATUS_MISALIGNED_IO
//
// MessageText:
//
// A mis-aligned IO request buffer was used.
//
inline constexpr auto K_STATUS_MISALIGNED_IO = static_cast<ktl::StatusCode>(0xE0FF0002u);

//
// MessageId: K_STATUS_SHUTDOWN_PENDING
//
// MessageText:
//
// The operation could not be completed because a shutdown is pending.
//
inline constexpr auto K_STATUS_SHUTDOWN_PENDING = static_cast<ktl::StatusCode>(0xE0FF0003u);

//
// MessageId: K_STATUS_BUFFER_TOO_SMALL
//
// MessageText:
//
// The buffer passed is too small.
//
inline constexpr auto K_STATUS_BUFFER_TOO_SMALL = static_cast<ktl::StatusCode>(0x20FF0014u);

//
// MessageId: K_STATUS_INVALID_STREAM_FORMAT
//
// MessageText:
//
// The stream format is invalid.
//
inline constexpr auto K_STATUS_INVALID_STREAM_FORMAT = static_cast<ktl::StatusCode>(0xE0FF0015u);

//
// MessageId: K_STATUS_OBJECT_ACTIVATION_FAILED
//
// MessageText:
//
// Object activation failed.
//
inline constexpr auto K_STATUS_OBJECT_ACTIVATION_FAILED = static_cast<ktl::StatusCode>(0xE0FF0016u);

//
// MessageId: K_STATUS_UNEXPECTED_METADATA_READ
//
// MessageText:
//
// Metadata was not expected to be read.
//
inline constexpr auto K_STATUS_UNEXPECTED_METADATA_READ = static_cast<ktl::StatusCode>(0xE0FF0017u);

//
// MessageId: K_STATUS_NO_MORE_EXTENSION_BUFFERS
//
// MessageText:
//
// No more extension buffers are available.
//
inline constexpr auto K_STATUS_NO_MORE_EXTENSION_BUFFERS = static_cast<ktl::StatusCode>(0xE0FF0018u);

//
// MessageId: K_STATUS_SCOPE_END
//
// MessageText:
//
// Scope End.
//
inline constexpr auto K_STATUS_SCOPE_END = static_cast<ktl::StatusCode>(0x20FF0019u);

//
// MessageId: K_STATUS_INVALID_UNKNOWN_EXTENSION_BUFFERS
//
// MessageText:
//
// An invalid or unknown extension buffer was encountered.
//
inline constexpr auto K_STATUS_INVALID_UNKNOWN_EXTENSION_BUFFERS = static_cast<ktl::StatusCode>(0xE0FF001Au);

//
// MessageId: K_STATUS_COULD_NOT_READ_STREAM
//
// MessageText:
//
// Stream count not be read.
//
inline constexpr auto K_STATUS_COULD_NOT_READ_STREAM = static_cast<ktl::StatusCode>(0xE0FF001Bu);

//
// MessageId: K_STATUS_NO_MORE_UNKNOWN_BUFFERS
//
// MessageText:
//
// There are no more unknown buffers.
//
inline constexpr auto K_STATUS_NO_MORE_UNKNOWN_BUFFERS = static_cast<ktl::StatusCode>(0xE0FF001Cu);

//
// MessageId: K_STATUS_XML_END_OF_INPUT
//
// MessageText:
//
// Reached the end of XML input.
//
inline constexpr auto K_STATUS_XML_END_OF_INPUT = static_cast<ktl::StatusCode>(0xE0FF001Du);

//
// MessageId: K_STATUS_XML_HEADER_ERROR
//
// MessageText:
//
// An XML header error was encountered.
//
inline constexpr auto K_STATUS_XML_HEADER_ERROR = static_cast<ktl::StatusCode>(0xE0FF001Eu);

//
// MessageId: K_STATUS_XML_INVALID_ATTRIBUTE
//
// MessageText:
//
// An invalid XML attribute error was encountered.
//
inline constexpr auto K_STATUS_XML_INVALID_ATTRIBUTE = static_cast<ktl::StatusCode>(0xE0FF001Fu);

//
// MessageId: K_STATUS_XML_SYNTAX_ERROR
//
// MessageText:
//
// An invalid XML syntax error was encountered.
//
inline constexpr auto K_STATUS_XML_SYNTAX_ERROR = static_cast<ktl::StatusCode>(0xE0FF0020u);

//
// MessageId: K_STATUS_XML_INVALID_NAME
//
// MessageText:
//
// An invalid XML name error was encountered.
//
inline constexpr auto K_STATUS_XML_INVALID_NAME = static_cast<ktl::StatusCode>(0xE0FF0021u);

//
// MessageId: K_STATUS_XML_PARSER_LIMIT
//
// MessageText:
//
// The XML parser limit was reached.
//
inline constexpr auto K_STATUS_XML_PARSER_LIMIT = static_cast<ktl::StatusCode>(0xE0FF0022u);

//
// MessageId: K_STATUS_XML_MISMATCHED_ELEMENT
//
// MessageText:
//
// A mismatched XML element was encountered.
//
inline constexpr auto K_STATUS_XML_MISMATCHED_ELEMENT = static_cast<ktl::StatusCode>(0xE0FF0023u);

//
// MessageId: K_STATUS_OBJECT_NOT_CLOSED
//
// MessageText:
//
// The object is not closed.
//
inline constexpr auto K_STATUS_OBJECT_NOT_CLOSED = static_cast<ktl::StatusCode>(0xE0FF0024u);

//
// MessageId: K_STATUS_OBJECT_NOT_ATTACHED
//
// MessageText:
//
// The object is not attached.
//
inline constexpr auto K_STATUS_OBJECT_NOT_ATTACHED = static_cast<ktl::StatusCode>(0xE0FF0025u);

//
// MessageId: K_STATUS_OBJECT_UNKNOWN_TYPE
//
// MessageText:
//
// The object type is unknown.
//
inline constexpr auto K_STATUS_OBJECT_UNKNOWN_TYPE = static_cast<ktl::StatusCode>(0xE0FF0026u);

//
// MessageId: K_STATUS_IOCP_ERROR
//
// MessageText:
//
// An error occurred with an IOCP operation.
//
inline constexpr auto K_STATUS_IOCP_ERROR = static_cast<ktl::StatusCode>(0xE0FF0027u);

//
// MessageId: K_STATUS_HTTP_API_CALL_FAILURE
//
// MessageText:
//
// A call to an http API (http.sys) function failed.
//
inline constexpr auto K_STATUS_HTTP_API_CALL_FAILURE = static_cast<ktl::StatusCode>(0xE0FF0028u);

//
// MessageId: K_STATUS_WEBSOCKET_API_CALL_FAILURE
//
// MessageText:
//
// A call to a WebSocket Protocol Component API function failed.
//
inline constexpr auto K_STATUS_WEBSOCKET_API_CALL_FAILURE = static_cast<ktl::StatusCode>(0xE0FF0029u);

//
// MessageId: K_STATUS_WEBSOCKET_STANDARD_VIOLATION
//
// MessageText:
//
// The WebSocket standard was violated.
//
inline constexpr auto K_STATUS_WEBSOCKET_STANDARD_VIOLATION = static_cast<ktl::StatusCode>(0xE0FF0030u);

//
// MessageId: K_STATUS_PROTOCOL_TIMEOUT
//
// MessageText:
//
// A protocol-defined timeout has been exceeded.
//
inline constexpr auto K_STATUS_PROTOCOL_TIMEOUT = static_cast<ktl::StatusCode>(0xE0FF0031u);

//
// MessageId: K_STATUS_OUT_OF_BOUNDS
//
// MessageText:
//
// An integer value was outside the allowed range.
//
inline constexpr auto K_STATUS_OUT_OF_BOUNDS = static_cast<ktl::StatusCode>(0xE0FF0032u);

//
// MessageId: K_STATUS_TRUNCATED_TRANSPORT_SEND
//
// MessageText:
//
// The transport failed to fully send the requested bytes.
//
inline constexpr auto K_STATUS_TRUNCATED_TRANSPORT_SEND = static_cast<ktl::StatusCode>(0xE0FF0033u);

//
// MessageId: K_STATUS_API_CLOSED
//
// MessageText:
//
// The called API is closed, and is not valid to be called in this state.
//
inline constexpr auto K_STATUS_API_CLOSED = static_cast<ktl::StatusCode>(0xE0FF0034u);

//
// MessageId: K_STATUS_WINHTTP_API_CALL_FAILURE
//
// MessageText:
//
// A call to a Winhttp API function failed.
//
inline constexpr auto K_STATUS_WINHTTP_API_CALL_FAILURE = static_cast<ktl::StatusCode>(0xE0FF0035u);

//
// MessageId: K_STATUS_WINHTTP_ERROR
//
// MessageText:
//
// A Winhttp error occurred.
//
inline constexpr auto K_STATUS_WINHTTP_ERROR = static_cast<ktl::StatusCode>(0xE0FF0036u);

//
// MessageId: K_STATUS_OPTION_UNSUPPORTED
//
// MessageText:
//
// The requested option is unsupported.
//
inline constexpr auto K_STATUS_OPTION_UNSUPPORTED = static_cast<ktl::StatusCode>(0xE0FF0037u);

/***************************************************************************/
/*                   NTSTATUS codes for KBTree                             */
/***************************************************************************/
//
// MessageId: B_STATUS_IDEMPOTENCE
//
// MessageText:
//
// Idempotence.
//
inline constexpr auto B_STATUS_IDEMPOTENCE = static_cast<ktl::StatusCode>(0xE0BB0064u);

//
// MessageId: B_STATUS_RECORD_EXISTS
//
// MessageText:
//
// Record already exists.
//
inline constexpr auto B_STATUS_RECORD_EXISTS = static_cast<ktl::StatusCode>(0xE0BB0065u);

//
// MessageId: B_STATUS_RECORD_NOT_EXIST
//
// MessageText:
//
// Record does not exist.
//
inline constexpr auto B_STATUS_RECORD_NOT_EXIST = static_cast<ktl::StatusCode>(0xE0BB0066u);

//
// MessageId: B_STATUS_CONDITIONAL_CHECK_FAIL
//
// MessageText:
//
// Conditional check failed.
//
inline constexpr auto B_STATUS_CONDITIONAL_CHECK_FAIL = static_cast<ktl::StatusCode>(0xE0BB0067u);

/***************************************************************************/
/*                   NTSTATUS codes for KTL Logger                         */
/***************************************************************************/
//
// MessageId: K_STATUS_LOG_STRUCTURE_FAULT
//
// MessageText:
//
// The log structure is corrupt.
//
inline constexpr auto K_STATUS_LOG_STRUCTURE_FAULT = static_cast<ktl::StatusCode>(0xE0FC0001u);

//
// MessageId: K_STATUS_LOG_INVALID_LOGID
//
// MessageText:
//
// The log id is invalid.
//
inline constexpr auto K_STATUS_LOG_INVALID_LOGID = static_cast<ktl::StatusCode>(0xE0FC0002u);

//
// MessageId: K_STATUS_LOG_RESERVE_TOO_SMALL
//
// MessageText:
//
// The log reservation is not large enough.
//
inline constexpr auto K_STATUS_LOG_RESERVE_TOO_SMALL = static_cast<ktl::StatusCode>(0xE0FC0003u);

//
// MessageId: K_STATUS_LOG_DATA_FILE_FAULT
//
// MessageText:
//
// The log file is in an inconsistent state.
//
inline constexpr auto K_STATUS_LOG_DATA_FILE_FAULT = static_cast<ktl::StatusCode>(0xE0FC0004u);

