// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ErrorCode.h"
#include "Common/ComBaseImports.h"
import opensf.fabriccommon.internal;
#include "Common/NtStatusInterop.h"
#include "Common/ProcessInfo.h"
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/CommonEventSource.h"
#include "Common/ErrorCodeValue.h"
#include "Common/LogLevel.h"
#include "Common/StringLiteral.h"
#include "Common/TraceTaskCodes.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.error;

using namespace Common;

constexpr std::uint32_t UninitializedTid = 0;

StringLiteral const TraceComponent("ErrorCode");

//
// ErrorCode
//

ErrorCode::ErrorCode()
    : value_(ErrorCodeValue::Success),
      message_(),
      messageTid_(UninitializedTid),
      read_(false),
      enableOverwriteCheck_(false)
{
}

ErrorCode::ErrorCode(ErrorCode const& other)
    : value_(other.ReadValue()),
      message_(other.message_),
      messageTid_(other.messageTid_),
      read_(false),
      enableOverwriteCheck_(false)
{
}

ErrorCode::ErrorCode(ErrorCode && other) noexcept
    : value_(other.ReadValue()),
      message_(std::move(other.message_)),
      messageTid_(std::move(other.messageTid_)),
      read_(false),
      enableOverwriteCheck_(false)
{
}

ErrorCode::ErrorCode(ErrorCodeValue::Enum value)
    : value_(value),
      message_(),
      messageTid_(UninitializedTid),
      read_(false),
      enableOverwriteCheck_(false)
{
}

ErrorCode::ErrorCode(ErrorCodeValue::Enum value, std::wstring && msg)
    : value_(value),
      message_(std::move(msg)),
      messageTid_(UninitializedTid),
      read_(false),
      enableOverwriteCheck_(false)
{
}

ErrorCode::~ErrorCode()
{
    if (messageTid_ != UninitializedTid)
    {
        auto hr = ::FabricClearLastErrorMessage(messageTid_);
        if (FAILED(hr))
        {
            Trace.WriteWarning(TraceComponent, "~FabricClearLastErrorMessage({0}) failed: hr = {1}", messageTid_, hr);
        }
    }
}

ErrorCode & ErrorCode::operator=(ErrorCode const& other)
{
    if (this->TryAssignFrom(other, false))
    {
        message_ = other.message_;
    }

    return *this;
}

ErrorCode & ErrorCode::operator=(ErrorCode && other)
{
    if (this->TryAssignFrom(other, false))
    {
        message_ = std::move(other.message_);
    }

    return *this;
}

void ErrorCode::Overwrite(ErrorCode const& other)
{
    if (this->TryAssignFrom(other, true))
    {
        message_ = other.message_;
    }
}

void ErrorCode::Overwrite(ErrorCode && other)
{
    if (this->TryAssignFrom(other, true))
    {
        message_ = std::move(other.message_);
    }
}

ErrorCode & ErrorCode::Reset(ErrorCodeValue::Enum newValue)
{
    if (this->TryAssignFrom(newValue, false))
    {
        enableOverwriteCheck_ = false;
    }

    return *this;
}

ErrorCodeValue::Enum ErrorCode::ReadValue() const noexcept
{
    read_ = true;
    return value_;
}

bool ErrorCode::IsSuccess() const
{
    return ReadValue() == ErrorCodeValue::Success;
}

bool ErrorCode::IsError(ErrorCodeValue::Enum value) const
{
    return ReadValue() == value;
}

bool ErrorCode::IsWin32Error(std::uint32_t win32Error) const
{
    return ReadValue() == static_cast<ErrorCodeValue::Enum>(opensf::win32::FromWin32(win32Error));
}

bool Common::NtStatusInterop::Matches(ErrorCode const & error, Status status)
{
    return error.ReadValue() == static_cast<ErrorCodeValue::Enum>(opensf::win32::FromNt(status));
}

void ErrorCode::SetThreadErrorMessage() const
{
    if (value_ != ErrorCodeValue::Success && !message_.empty())
    {
        if (messageTid_ != UninitializedTid)
        {
            auto hr = ::FabricClearLastErrorMessage(messageTid_);
            if (FAILED(hr))
            {
                Trace.WriteWarning(TraceComponent, "FabricClearLastErrorMessage({0}) failed: hr = {1}", messageTid_, hr);
            }
        }

        DWORD tid = messageTid_;
        auto hr = ::FabricSetLastErrorMessage(message_.c_str(), &tid);
        messageTid_ = tid;
        if (FAILED(hr))
        {
            Trace.WriteWarning(TraceComponent, "FabricSetLastErrorMessage failed: hr = {0}", hr);
        }
    }
}

std::wstring ErrorCode::GetAndClearThreadErrorMessage()
{
    return GetThreadErrorMessage(true);
}

std::wstring ErrorCode::GetThreadErrorMessage()
{
    return GetThreadErrorMessage(false);
}

std::wstring ErrorCode::GetThreadErrorMessage(bool clear)
{
    std::wstring result;
    ComPointer<IFabricStringResult> stringCPtr;
    auto hr = ::FabricGetLastErrorMessage(stringCPtr.InitializationAddress());

    if (SUCCEEDED(hr))
    {
        if (clear)
        {
            hr = ::FabricClearLastErrorMessage(ProcessInfo::CurrentThreadId());
            if (FAILED(hr))
            {
                Trace.WriteWarning(TraceComponent, "FabricClearLastErrorMessage, failed: hr = {0}", hr);
            }
        }

        hr = StringUtility::LpcwstrToWstring(stringCPtr->get_String(), true, result);
        if (FAILED(hr))
        {
            Trace.WriteWarning(TraceComponent, "FabricGetLastErrorMessage, LPCWSTR->wstring failed: hr = {0}", hr);
        }
    }
    else
    {
        Trace.WriteWarning(TraceComponent, "FabricGetLastErrorMessage failed: hr = {0}", hr);
    }

    return result;
}

void ErrorCode::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    w << value_;
}

void ErrorCode::WriteToEtw(std::uint16_t contextSequenceId) const
{
    std::wstring temp;
    StringWriter(temp).Write("{0}", value_);

    CommonEventSource::Events->ErrorCode(contextSequenceId, temp);
}

SfResult ErrorCode::ToHResult() const
{
    ErrorCodeValue::Enum value = ReadValue();

    // Add Conversion from Internal ErrorCodes to Public ErrorCodes here
    // WARNING: This conversion will loose information, if these values round trip 
    // to and from public API surface. If you need to preserve the different 
    // error code values, that survies round trips, add a new public ErrorCode
    switch (value)
    {
        case ErrorCodeValue::HostingServiceTypeAlreadyRegisteredToSameRuntime:
            value = ErrorCodeValue::HostingServiceTypeAlreadyRegistered;
            break;


        case ErrorCodeValue::HostingServiceTypeNotOwned:
            value = ErrorCodeValue::HostingServiceTypeNotRegistered;
            break;
    }

    return static_cast<SfResult>(value);
}

Common::NtStatusInterop::Status Common::NtStatusInterop::FromErrorCode(ErrorCode const & error)
{
    return error.ToHResult() & ~opensf::win32::NtFacilityBit;
}

ErrorCode ErrorCode::FromHResult(SfResult hr)
{
    return FromHResult(hr, false);
}

ErrorCode ErrorCode::FromHResult(SfResult hr, bool captureThreadErrorMessage)
{
    if (SUCCEEDED(hr))
    {
        return ErrorCode(ErrorCodeValue::Success);
    }

    if (!captureThreadErrorMessage)
    {
        return ErrorCode(static_cast<ErrorCodeValue::Enum>(hr));
    }
    else
    {
        return FromHResult(hr, GetAndClearThreadErrorMessage());
    }
}

ErrorCode ErrorCode::FromHResult(SfResult hr, std::wstring && message)
{
    if (SUCCEEDED(hr))
    {
        return ErrorCode(ErrorCodeValue::Success, std::move(message));
    }
    
    return ErrorCode(static_cast<ErrorCodeValue::Enum>(hr), std::move(message));
}

ErrorCode ErrorCode::FromWin32Error()
{
    return FromWin32Error(opensf::os::last_error());
}

ErrorCode ErrorCode::FromWin32Error(std::uint32_t win32Error)
{
    return FromHResult(opensf::win32::FromWin32(win32Error));
}

ErrorCode Common::NtStatusInterop::ToErrorCode(Status status)
{
    return ErrorCode::FromHResult(opensf::win32::FromNt(status));
}

ErrorCode ErrorCode::FromErrno()
{
    return FromErrno(opensf::os::errno_code().value());
}

ErrorCode ErrorCode::FromErrno(int error)
{
    // Preserve SF's historical HRESULT encoding for raw errno values.
    return FromHResult(opensf::win32::FromWin32(error));
}

bool ErrorCode::IsErrno(int error) const
{
    return ReadValue() == static_cast<ErrorCodeValue::Enum>(opensf::win32::FromWin32(error));
}

ErrorCode ErrorCode::TraceReturn(
    ErrorCode const error, 
    TraceTaskCodes::Enum const & taskCode, 
    StringLiteral const & traceType,
    std::wstring const & traceId,
    StringLiteral const & operation)
{
    
    if (error.IsSuccess())
    {
        TraceNoise(taskCode, traceType, traceId,  "Operation:{0}, Result={1}", operation, error);
    }
    else
    {
        TraceWarning(taskCode, traceType, traceId,  "Operation:{0}, Result={1}", operation, error);
    }

    return error;
}

ErrorCode ErrorCode::TraceReturn(
    ErrorCode const error, 
    TraceTaskCodes::Enum const & taskCode, 
    StringLiteral const & traceType,
    StringLiteral const & operation)
{
    
    if (error.IsSuccess())
    {
        TraceNoise(taskCode, traceType, "Operation:{0}, Result={1}", operation, error);
    }
    else
    {
        TraceWarning(taskCode, traceType, "Operation:{0}, Result={1}", operation, error);
    }

    return error;
}

std::wstring ErrorCode::ErrorCodeValueToString() const
{
    std::wstring valueString;
    StringWriter writer(valueString);
    writer.Write(static_cast<ErrorCodeValue::Enum>(value_));
    return valueString;
}

ErrorCode ErrorCode::FirstError(ErrorCode const & left, ErrorCode const & right)
{
    if (!left.IsSuccess())
    {
        // discard right value
        right.ReadValue();
        return left;
    }
    else
    {
        return right;
    }
}

LogLevel::Enum ErrorCode::ToLogLevel(
    LogLevel::Enum errorLevel,
    LogLevel::Enum successLevel)
{
    if (this->IsSuccess())
    {
        return successLevel;
    }
    else
    {
        return errorLevel;
    }
}

bool ErrorCode::TryAssignFrom(ErrorCode const& other, bool allowOverwrite)
{
    if (this != &other)
    {
        // Read other value before asserting.  This prevents other from asserting in cases
        // where we assert.
        //
        auto otherValue = other.ReadValue();

        if (allowOverwrite)
        {
            if ((value_ != ErrorCodeValue::Success) && (otherValue == ErrorCodeValue::Success))
            {
                Assert::CodingError("Cannot overwrite error value {0} with Success.", value_);
            }
        }
        else
        {
            ASSERT_IF(enableOverwriteCheck_ && !read_, "ErrorCode {0} was not read", value_);
        }

        value_ = otherValue;
        messageTid_ = other.messageTid_;
        read_ = false;
        enableOverwriteCheck_ = true;

        return true;
    }
    else
    {
        return false;
    }
}

std::string ErrorCode::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "{0}";
    std::size_t index = 0;

    traceEvent.AddEventField<Common::ErrorCodeValue::Trace>(format, name + ".val", index);

    return format;
}

void ErrorCode::FillEventData(Common::TraceEventContext & context) const
{
    context.WriteCopy<unsigned int>(static_cast<unsigned int>(value_));
}

//
// FirstErrorTracker
//

FirstErrorTracker::FirstErrorTracker()
    : value_(ErrorCodeValue::Success)
{
    static_assert(alignof(FirstErrorTracker) >= std::atomic_ref<ErrorCodeValue::Enum>::required_alignment);
}

ErrorCodeValue::Enum FirstErrorTracker::ReadValue() const
{
    return std::atomic_ref(value_).load();
}

void FirstErrorTracker::Update(ErrorCode newValue)
{
    auto expected = ErrorCodeValue::Success;
    std::atomic_ref(value_).compare_exchange_strong(expected, newValue.ReadValue());
}
