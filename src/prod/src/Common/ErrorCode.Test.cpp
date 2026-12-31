// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ErrorCode.h"
import opensf.win32.errors;
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/Atomics.h"
#include "Common/Bique.h"
#include "Common/DateTime.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Random.h"
#include "Common/Serialization.h"
#include "Common/StringLiteral.h"
#include "Common/Threadpool.h"
#include "Common/WaitHandle.h"
#include "Common/Throw.h"

import std;
import boost.ut;
import opensf.fabrictypes;
import opensf.common.tracing;
import opensf.os.error;

using boost::ut::expect;
using boost::ut::fatal;

Common::StringLiteral const TraceType("ErrorCodeTest");

namespace Common
{
    struct LoopbackStream : public ByteStream<LoopbackStream>
    {
        void WriteBytes(void const * buf, std::size_t size)
        {
            Trace.WriteInfo(TraceType, "writing {0} bytes", size); 
            std::byte const * begin = reinterpret_cast<std::byte const*>(buf);
            q_.insert(q_.end(), begin, begin + size);
        }
        void ReadBytes(void * buf, std::size_t size)
        {
            Trace.WriteInfo(TraceType, "reading {0} bytes", size); 
            std::byte * begin = reinterpret_cast<std::byte*>(buf);
            q_.pop_front_n(size, begin);
        }
        bool empty() { return q_.empty(); }
    private:
        bique<std::byte> q_;
    };

    class TestErrorCode
    {
    protected:
        ErrorCode GetErrorCode()
        {
            return ErrorCode();
        }
    };

    namespace ErrorCodeTests
    {
    struct Cases : TestErrorCode
    {
        void BasicErrorCodeTest();
        void TransferErrorCodeTest();
        void UnreadErrorCodeTest();
        void InternalErrorCodePositionTest();
        void ThreadErrorMessageTest();
    };

    void Cases::BasicErrorCodeTest()
    {
        ErrorCode successErrorCode;
        expect(successErrorCode.IsSuccess()) << fatal;

        ErrorCode timeoutErrorCode(ErrorCodeValue::Timeout);
        expect(!(timeoutErrorCode.IsSuccess())) << fatal;

        ErrorCode faultErrorCode(ErrorCodeValue::RoutingNodeDoesNotMatchFault);
        expect(!(faultErrorCode.IsSuccess())) << fatal;

        // Ensure that we have not used all reserved HRESULT values.
        auto firstInternal = static_cast<int>(ErrorCodeValue::FIRST_INTERNAL_ERROR_CODE_MINUS_ONE) + 1;
        auto lastPublic = static_cast<int>(::FABRIC_E_LAST_USED_HRESULT);
        expect(lastPublic < firstInternal) << fatal;

        // Ensure that internal HRESULT values are at the end of our reserved range.
        auto lastInternal = static_cast<int>(ErrorCodeValue::LAST_INTERNAL_ERROR_CODE);
        auto lastReserved = static_cast<int>(FABRIC_E_LAST_RESERVED_HRESULT);
        if (lastInternal != lastReserved)
        {
            auto actualCount = (lastInternal + 1) - firstInternal;
            auto specifiedCount = static_cast<int>(ErrorCodeValue::INTERNAL_ERROR_CODE_COUNT);

            Trace.WriteError(
                TraceType,
                "ErrorCodeValue::INTERNAL_ERROR_CODE_COUNT is {0} but should be {1}.  Please fix it before checking in.",
                specifiedCount,
                actualCount);

            expect(false) << Common::formatString("{0}", wformatString(
                    "ErrorCodeValue::INTERNAL_ERROR_CODE_COUNT is %d but should be %d.  Please fix it before checking in.",
                    specifiedCount,
                    actualCount).c_str()) << fatal;
        }
    }

    void Cases::TransferErrorCodeTest()
    {
        Trace.WriteInfo(TraceType, "Copy via assignment -- error1A should end up as 'read'");
        ErrorCode error1A;
        ErrorCode error2A = error1A;
        expect(error2A.IsSuccess()) << fatal;

        Trace.WriteInfo(TraceType, "Copy via constructor -- error1B should end up as 'read'");
        ErrorCode error1B;
        ErrorCode error2B(error1B);
        expect(error2B.IsSuccess()) << fatal;

        Trace.WriteInfo(TraceType, "Copy from function call -- inside of function, should end up as 'read'");
        ErrorCode fromFunctionCall = GetErrorCode();
        expect(fromFunctionCall.IsSuccess()) << fatal;
    }

    void Cases::UnreadErrorCodeTest()
    {
        Trace.WriteInfo(TraceType, "Verify overwriting empty ErrorCode does not throw, but then subsequent overwrite throws.");
        ErrorCode error2;
        error2 = ErrorCode::Success();

        {
            Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
            expect(boost::ut::throws<std::system_error>([&] { { error2 = ErrorCode::Success(); }; })) << fatal;
        }

        error2.ReadValue();
    }

    void Cases::InternalErrorCodePositionTest()
    {
        // ensure that the value of the following internal error code does not change
        // as the new internal error code are added at the top of the internal error code range
        // see comment in ErrorCodeValue.h

        auto lastInternal = static_cast<int>(ErrorCodeValue::LAST_INTERNAL_ERROR_CODE);
        auto abandonedFileWriteLockFoundError = static_cast<int>(ErrorCodeValue::AbandonedFileWriteLockFound);
        
        if (lastInternal != abandonedFileWriteLockFoundError)
        {
              Trace.WriteError(
                TraceType,
                "ErrorCodeValue::LAST_INTERNAL_ERROR_CODE MUST BE AbandonedFileWriteLockFound to maintain compatibility. Please add internal error code at the top of the INTERNAL error code range.");
        }
    }

    void Cases::ThreadErrorMessageTest()
    {
        std::int32_t threadCount = 200;

        int minSleep = 0;
        int maxSleep = 50;

        atomic_long completedCount(threadCount);
        ManualResetEvent completedEvent(false);

        Random rand(static_cast<int>(DateTime::Now().Ticks));

        for (auto ix=0; ix<threadCount; ++ix)
        {
            std::int32_t index = ix;
            Threadpool::Post([&, index]()
            {
                auto inData = wformatString("error message {0}", index);

                std::this_thread::sleep_for(std::chrono::milliseconds(rand.Next(minSleep, maxSleep)));

                {
                    ErrorCode error(ErrorCodeValue::OperationFailed, wformatString(inData));

                    error.SetThreadErrorMessage();

                    std::this_thread::sleep_for(std::chrono::milliseconds(rand.Next(minSleep, maxSleep)));

                    std::wstring outData1 = ErrorCode::GetThreadErrorMessage();

                    expect(outData1 == inData) << Common::formatString("{0}", wformatString("[{0}] read '{1}'", index, outData1).c_str()) << fatal;
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(rand.Next(minSleep, maxSleep)));

                std::wstring outData2 = ErrorCode::GetThreadErrorMessage();

                expect(outData2.empty()) << Common::formatString("{0}", wformatString("[{0}] read '{1}'", index, outData2).c_str()) << fatal;

                if (--completedCount == 0)
                {
                    completedEvent.Set();
                }
            });
        }

        completedEvent.WaitOne();

        // test copy
        {
            std::wstring msg(L"my error message 1");
            ErrorCode error1(ErrorCodeValue::OperationFailed, wformatString(msg));

            ErrorCode error2(error1);
            expect(error1.Message == error2.Message) << Common::formatString("{0}", wformatString("{0} == {1}", error1.Message, error2.Message).c_str()) << fatal;
            expect(error2.Message == msg) << fatal;
            expect(error2.IsError(ErrorCodeValue::OperationFailed)) << fatal;

            ErrorCode error3 = error1;
            expect(error1.Message == error3.Message) << Common::formatString("{0}", wformatString("{0} == {1}", error1.Message, error3.Message).c_str()) << fatal;
            expect(error3.Message == msg) << fatal;
            expect(error3.IsError(ErrorCodeValue::OperationFailed)) << fatal;

            ErrorCode error4;
            error4.Overwrite(error1);
            expect(error1.Message == error4.Message) << Common::formatString("{0}", wformatString("{0} == {1}", error1.Message, error4.Message).c_str()) << fatal;
            expect(error4.Message == msg) << fatal;
            expect(error4.IsError(ErrorCodeValue::OperationFailed)) << fatal;
        }

        // test move
        {
            std::wstring msg(L"my error message 2");
            ErrorCode error1(ErrorCodeValue::OperationFailed, wformatString(msg));

            ErrorCode error2(std::move(error1));
            expect(error1.Message != error2.Message) << Common::formatString("{0}", wformatString("{0} != {1}", error1.Message, error2.Message).c_str()) << fatal;
            expect(error1.Message.empty()) << fatal;
            expect(error2.Message == msg) << fatal;
            expect(error2.IsError(ErrorCodeValue::OperationFailed)) << fatal;

            ErrorCode error3 = std::move(error2);
            expect(error2.Message != error3.Message) << Common::formatString("{0}", wformatString("{0} != {1}", error2.Message, error3.Message).c_str()) << fatal;
            expect(error2.Message.empty()) << fatal;
            expect(error3.Message == msg) << fatal;
            expect(error3.IsError(ErrorCodeValue::OperationFailed)) << fatal;

            ErrorCode error4;
            error4.Overwrite(std::move(error3));
            expect(error3.Message != error4.Message) << Common::formatString("{0}", wformatString("{0} != {1}", error3.Message, error4.Message).c_str()) << fatal;
            expect(error3.Message.empty()) << fatal;
            expect(error4.Message == msg) << fatal;
            expect(error4.IsError(ErrorCodeValue::OperationFailed)) << fatal;
        }
    }

    static const boost::ut::suite<"ErrorCodeTests"> tests = []
    {
        using boost::ut::operator""_test;
        "ErrorCodeTests/BasicErrorCodeTest"_test = [] { Cases().BasicErrorCodeTest(); };
        "ErrorCodeTests/LastErrorUsesTheSameCategoryAcrossHeadersAndModules"_test = []
        {
            opensf::os::set_last_error(opensf::win32::InvalidParameter);
            auto error = ErrorCode::FromWin32Error();
            expect(error.IsWin32Error(opensf::win32::InvalidParameter));
            try
            {
                CHK_WBOOL((opensf::os::set_last_error(opensf::win32::InvalidParameter), false));
                expect(false) << "CHK_WBOOL did not throw";
            }
            catch (std::system_error const & failure)
            {
                expect(failure.code() == opensf::os::windows_error_code(opensf::win32::InvalidParameter));
            }

            try
            {
                CHK_W32(opensf::win32::AccessDenied);
                expect(false) << "CHK_W32 did not throw";
            }
            catch (std::system_error const & failure)
            {
                expect(failure.code() == opensf::os::windows_error_code(opensf::win32::AccessDenied));
            }
        };
        "ErrorCodeTests/TransferErrorCodeTest"_test = [] { Cases().TransferErrorCodeTest(); };
        "ErrorCodeTests/UnreadErrorCodeTest"_test = [] { Cases().UnreadErrorCodeTest(); };
        "ErrorCodeTests/InternalErrorCodePositionTest"_test = [] { Cases().InternalErrorCodePositionTest(); };
        "ErrorCodeTests/ThreadErrorMessageTest"_test = [] { Cases().ThreadErrorMessageTest(); };
    };
    }

    class TestFirstErrorTracker
    {};

    namespace FirstErrorTrackerTests
    {
    struct Cases : TestFirstErrorTracker
    {
        void BasicFirstErrorTrackerTest();
    };

    void Cases::BasicFirstErrorTrackerTest()
    {
        FirstErrorTracker errorTracker;
        expect(errorTracker.ReadValue() == ErrorCodeValue::Success) << fatal;

        errorTracker.Update(ErrorCodeValue::Success);
        expect(errorTracker.ReadValue() == ErrorCodeValue::Success) << fatal;

        errorTracker.Update(ErrorCodeValue::StaleRequest);
        expect(errorTracker.ReadValue() == ErrorCodeValue::StaleRequest) << fatal;

        errorTracker.Update(ErrorCodeValue::Success);
        expect(errorTracker.ReadValue() == ErrorCodeValue::StaleRequest) << fatal;
    }

    static const boost::ut::suite<"FirstErrorTrackerTests"> tests = []
    {
        using boost::ut::operator""_test;
        "FirstErrorTrackerTests/BasicFirstErrorTrackerTest"_test = [] { Cases().BasicFirstErrorTrackerTest(); };
    };
    }
}
