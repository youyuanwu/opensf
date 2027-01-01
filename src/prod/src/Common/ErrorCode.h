// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include "Common/ErrorCodeValue.h"
#include "Common/LogLevel.h"
#include "Common/StringLiteral.h"
#include "Common/TraceTaskCodes.h"
#include "Common/Win32Types.h"

struct FabricSerializationHelper;

namespace Common
{
    class FormatOptions;
    class TextWriter;
    class TraceEvent;
    class TraceEventContext;

    class ErrorCode
    {
    public:
        ErrorCode();
        ErrorCode(ErrorCode const&);
        ErrorCode(ErrorCode &&) noexcept;
        ErrorCode(ErrorCodeValue::Enum);
        ErrorCode(ErrorCodeValue::Enum, std::wstring && msg);
        ~ErrorCode();

        ErrorCode & operator=(ErrorCode const&);
        ErrorCode & operator=(ErrorCode &&);
        void Overwrite(ErrorCode const&);
        void Overwrite(ErrorCode &&);
        ErrorCode & Reset(ErrorCodeValue::Enum newValue = ErrorCodeValue::Success);

        ErrorCodeValue::Enum ReadValue() const noexcept;

        __declspec(property(get=get_Message)) std::wstring const & Message;
        inline std::wstring const& get_Message() const { return message_; }
        std::wstring TakeMessage() { return std::move(message_); }

        static inline ErrorCode Success() { return ErrorCodeValue::Success; }

        bool IsSuccess() const;
        bool IsError(ErrorCodeValue::Enum value) const;
        bool IsWin32Error(std::uint32_t win32Error) const;
        bool IsErrno(int error) const;

        void SetThreadErrorMessage() const;
        static std::wstring GetThreadErrorMessage();        
        static std::wstring GetAndClearThreadErrorMessage();

        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);
        void FillEventData(Common::TraceEventContext & context) const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;
        void WriteToEtw(std::uint16_t contextSequenceId) const;
        std::wstring ErrorCodeValueToString() const;

        SfResult ToHResult() const;
        static ErrorCode FromHResult(SfResult);
        static ErrorCode FromHResult(SfResult, std::wstring && message);
        static ErrorCode FromHResult(SfResult hr, bool captureThreadErrorMessage);
        static ErrorCode FromWin32Error();
        static ErrorCode FromWin32Error(std::uint32_t win32Error);
        static ErrorCode FromErrno();
        static ErrorCode FromErrno(int error);

        static ErrorCode TraceReturn(
            ErrorCode const error, 
            TraceTaskCodes::Enum const & taskCode, 
            StringLiteral const & traceType,
            std::wstring const & traceId,
            StringLiteral const & operation);
        static ErrorCode TraceReturn(
            ErrorCode const error, 
            TraceTaskCodes::Enum const & taskCode, 
            StringLiteral const & traceType,
            StringLiteral const & operation);

        static ErrorCode FirstError(ErrorCode const & left, ErrorCode const & right);

        LogLevel::Enum ToLogLevel(
            LogLevel::Enum errorLevel = LogLevel::Warning,
            LogLevel::Enum successLevel = LogLevel::Noise);

        friend struct ::FabricSerializationHelper;

    private:
        static std::wstring GetThreadErrorMessage(bool clear);
        bool TryAssignFrom(ErrorCode const&, bool allowOverwrite);

        ErrorCodeValue::Enum value_;

        std::wstring message_;
        mutable std::uint32_t messageTid_;
        mutable bool read_;

        // This is set to true whenever we initialize or assign this from another ErrorCode.
        // If we initialize from an explicit ErrorCodeValue we do not need to check since
        // the code already knows the value.
        //
        mutable bool enableOverwriteCheck_;
    };

    // An atomic FirstError
    class FirstErrorTracker
    {
    public:
        FirstErrorTracker();

        ErrorCodeValue::Enum ReadValue() const;
        void Update(ErrorCode newValue);

    private:
        mutable ErrorCodeValue::Enum value_;
    };
}
