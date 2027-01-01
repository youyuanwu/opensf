// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Parse.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include "Common/AssertWF.h"
#include "Common/Random.h"
#include "Common/TryParse.h"

#include <stdlib.h>

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.common.strings;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    Common::StringLiteral const TraceType("ParseTests");
    namespace ParseTests
    {

    static void Smoke0()
    {
        int value = 101;
        auto retval = StringUtility::TryFromWString(L"0", value);
        expect(retval) << fatal;
        expect(value == 0) << fatal;

        unsigned int uvalue = 101;
        retval = StringUtility::TryFromWString(L"0", uvalue);
        expect(retval) << fatal;
        expect(uvalue == 0U) << fatal;
    }

    static void Smoke1()
    {
        std::int32_t i = 5;

        std::string s = "5";

        expect(Int32_Parse(s) == i) << fatal;
    }

    static void Smoke2()
    {
        expect(Int32_Parse("    12348 ") == 12348) << fatal;
    }

    static void Smoke3()
    {
        expect(Int32_Parse("-42") == -42) << fatal;
    }

    static void Smoke4()
    {
        expect(Int32_Parse(L"-42   ") == -42) << fatal;
    }

    static void Smoke5()
    {
        expect(Int32_Parse(std::wstring(L"5")) == 5) << fatal;
    }

    static void Smoke6()
    {
        // Expected format: [whitespace] [sign] [digits] [.digits] [ {e | E}[sign]digits]
        expect(Double_Parse(std::wstring(L"  3.14")) == 3.14) << fatal;
        expect(Double_Parse(std::string("-3.14")) == -3.14) << fatal;

        expect(Double_Parse(L"-3.14   ") == -3.14) << fatal;

        expect(Double_Parse(L"3.14e-2") == 3.14e-2) << fatal;
        expect(Double_Parse("3.14e8") == 3.14e8) << fatal;
        expect(Double_Parse("-3.14e3") == -3.14e3) << fatal;
        expect(Double_Parse("-3.14e8") == -3.14e8) << fatal;
        expect(Double_Parse("0") == 0) << fatal;
        expect(Double_Parse("-0") == 0) << fatal;
        expect(Double_Parse("0.0") == 0) << fatal;
        expect(Double_Parse("-0.0") == 0) << fatal;

        {
            auto value = std::numeric_limits<double>::min();
            std::stringstream ss;
            ss << value;

            auto parsed_by_strtod = strtod(ss.str().c_str(), nullptr);
            auto delta = std::abs(value - parsed_by_strtod);
            printf("value = %e, strtod = %e, abs(delta) = %e\n", value, parsed_by_strtod, delta);

            double parsedValue = 0;
            auto success = TryParseDouble(ss.str(), parsedValue);
            expect(success) << fatal;
            delta = std::abs(value - parsedValue);
            printf("value = %e, parsed = %e, abs(delta) = %e\n", value, parsedValue, delta);
            expect(delta <= 1e-300) << fatal;
        }

        {
            auto value = std::numeric_limits<double>::lowest();
            std::stringstream ss;
            ss << value;

            auto parsed_by_strtod = strtod(ss.str().c_str(), nullptr);
            auto delta = std::abs(value - parsed_by_strtod);
            printf("value = %e, strtod = %e, abs(delta) = %e\n", value, parsed_by_strtod, delta);

            double parsedValue = 0;
            auto success = TryParseDouble(ss.str(), parsedValue);
            expect(success) << fatal;

            delta = std::abs(value - parsedValue);
            printf("value = %e, parsed = %e, abs(delta) = %e\n", value, parsedValue, delta);
            expect(delta <= 0.00001*std::abs(value)) << fatal;

            expect(parsedValue == parsed_by_strtod) << fatal;
        }

        {
            auto value = std::numeric_limits<double>::max();
            std::stringstream ss;
            ss << value;

            auto parsed_by_strtod = strtod(ss.str().c_str(), nullptr);
            auto delta = std::abs(value - parsed_by_strtod);
            printf("value = %e, strtod = %e, abs(delta) = %e\n", value, parsed_by_strtod, delta);

            double parsedValue = 0;
            auto success = TryParseDouble(ss.str(), parsedValue);
            expect(success) << fatal;

            delta = std::abs(value - parsedValue);
            printf("value = %e, parsed = %e, abs(delta) = %e\n", value, parsedValue, delta);
            expect(delta <= 0.00001*value) << fatal;

            expect(parsedValue == parsed_by_strtod) << fatal;
        }

        Random r;
        for (int i = 0; i < 10; ++i)
        {
            auto value = r.NextDouble() * r.Next(std::numeric_limits<int>::max());
            std::stringstream ss;
            ss << value;

            auto parsed_by_strtod = strtod(ss.str().c_str(), nullptr);
            auto delta = std::abs(value - parsed_by_strtod);
            printf("value = %e, strtod = %e, abs(delta) = %e\n", value, parsed_by_strtod, delta);

            double parsedValue = 0;
            auto success = TryParseDouble(ss.str(), parsedValue);
            expect(success) << fatal;

            delta = std::abs(value - parsedValue);
            printf("value = %e, parsed = %e, abs(delta) = %e\n", value, parsedValue, delta);
            expect(delta <= 0.00001*std::abs(value)) << fatal;

            expect(parsedValue == parsed_by_strtod) << fatal;
        }
    }
	
    static void Smoke7()
    {
        std::string sMin;
        StringWriterA(sMin).Write("{0}", (std::numeric_limits<std::int64_t>::min()));

        std::string sMax;
        StringWriterA(sMax).Write("{0}", (std::numeric_limits<std::int64_t>::max()));

        expect(Int64_Parse(sMin) == std::numeric_limits<std::int64_t>::min()) << fatal;
        expect(Int64_Parse(sMax) == std::numeric_limits<std::int64_t>::max()) << fatal;
        expect(Int64_Parse("2767011611056432742") == 2767011611056432742) << fatal;
        expect(Int64_Parse("0") == 0) << fatal;
        expect(Int64_Parse("0x0") == 0) << fatal;
        expect(Int64_Parse("0x123456789a") == 0x123456789a) << fatal;
        expect(Int64_Parse("0x0123456789a") == 0x123456789a) << fatal;
        expect(Int64_Parse("0x000123456789a") == 0x123456789a) << fatal;

        std::int64_t result = 0;
        auto success = TryParseInt64("123456", result, 16);
        expect(success) << fatal;
        expect(result == 0x123456) << fatal;

        success = TryParseInt64("0xffffffffffffffff", result);
        expect(!(success)) << fatal;

        std::uint64_t uresult = 0;
        success = TryParseUInt64("0xffffffffffffffff", uresult);
        expect(success) << fatal;
        success = TryParseUInt64("ffffffffffffffff", uresult, 16);
        expect(success) << fatal;

        std::uint32_t uint32Result = 0;
        success = StringUtility::TryFromWString(L"0xffffffff", uint32Result);
        expect(success) << fatal;
        success = StringUtility::TryFromWString(L"ffffffff", uint32Result, 16);
        expect(success) << fatal;
    }

    static void TryFromWStringError()
    {
        bool b = false;
        auto retval = StringUtility::TryFromWString(L"notbool", b);
        expect(!(retval)) << fatal;

        int i = 0;
        retval = StringUtility::TryFromWString(L"notint", i);
        expect(!(retval)) << fatal;

        retval = StringUtility::TryFromWString(L"0x333", i, 10);
        expect(!(retval)) << fatal;

        unsigned short s = 0;
        retval = StringUtility::TryFromWString(L"notshort", s);
        expect(!(retval)) << fatal;

        retval = StringUtility::TryFromWString(L"999999", s);
        expect(!(retval)) << fatal;

        retval = StringUtility::TryFromWString(L"-1", s);
        expect(!(retval)) << fatal;
    }

    static void Underflow_Int16()
    {
        std::string s;
        StringWriterA(s).Write("{0}", (std::numeric_limits<std::int16_t>::min() - 1));

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int16_Parse(s); })) << fatal;
    }

    static void Overflow_Int16()
    {
        std::string s;
        StringWriterA(s).Write("{0}", (std::numeric_limits<std::int16_t>::max() + 1));

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        try
        {
            Int16_Parse(s);
            expect(false) << fatal;
        }
        catch (std::system_error const & error)
        {
            expect(error.code() == WinError(534));
            expect(std::string_view(error.what()).find("value doesn't fit a Int16") != std::string_view::npos);
        }
    }

    static void Underflow_Int32()
    {
        std::string s;
        StringWriterA(s).Write("{0}1", (std::numeric_limits<std::int32_t>::min()));

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int32_Parse(s); })) << fatal;
    }

    static void Overflow_Int32()
    {
        std::string s;
        StringWriterA(s).Write("{0}1", (std::numeric_limits<std::int32_t>::max()));

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int32_Parse(s); })) << fatal;
    }

    static void Underflow_Int64()
    {
        std::string s;
        StringWriterA(s).Write("{0}1", std::numeric_limits<std::int64_t>::min());

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int64_Parse(s); })) << fatal;
    }

    static void Int64Boundaries()
    {
        std::int64_t value;
        expect(TryParseInt64("-9223372036854775808", value)) << fatal;
        expect(value == std::numeric_limits<std::int64_t>::min()) << fatal;
        expect(!TryParseInt64("-9223372036854775809", value)) << fatal;
        expect(TryParseInt64(L"9223372036854775807", value)) << fatal;
        expect(value == std::numeric_limits<std::int64_t>::max()) << fatal;
        expect(!TryParseInt64(L"9223372036854775808", value)) << fatal;
    }

    static void IntegerSyntax()
    {
        std::int64_t signedValue;
        std::uint64_t unsignedValue;
        expect(TryParseInt64("  +010  ", signedValue) && signedValue == 10);
        expect(TryParseInt64(L" -fF ", signedValue, 16) && signedValue == -255);
        expect(TryParseInt64("-8000000000000000", signedValue, 16) &&
            signedValue == std::numeric_limits<std::int64_t>::min());
        expect(TryParseUInt64(L" 0Xff ", unsignedValue) && unsignedValue == 255);
        expect(TryParseUInt64("+18446744073709551615", unsignedValue) &&
            unsignedValue == std::numeric_limits<std::uint64_t>::max());
        expect(!TryParseUInt64(L"18446744073709551616", unsignedValue));
        expect(!TryParseUInt64("-0", unsignedValue));
        expect(!TryParseInt64("0xff", signedValue, 16));
        expect(!TryParseInt64(L"-0xff", signedValue));
        expect(!TryParseInt64("0x", signedValue));
        expect(!TryParseInt64("+-1", signedValue));
        expect(!TryParseInt64("\t42", signedValue));
        expect(!TryParseInt64(std::string("1\0x", 3), signedValue));
        expect(!TryParseUInt64(L"1\u0132", unsignedValue)); // low byte is ASCII '2'
        expect(TryParseUInt64(std::wstring(100, L'0') + L"42", unsignedValue) && unsignedValue == 42);
    }

    static void DecimalSyntax()
    {
        double value;
        expect(TryParseDouble("  +.125 ", value) && value == 0.125);
        expect(TryParseDouble(L" -1.25E+2  ", value) && value == -125);
        expect(TryParseDouble("-0.0", value) && std::signbit(value));
        expect(TryParseDouble("0.0012e1", value) && value == 0.012);
        expect(TryParseDouble(L"1.234567890123456789012345", value) && value == 1.2345678901234567);
        expect(TryParseDouble("1e-309", value) && value == 1e-309);
        expect(!TryParseDouble("3.14 Followed by some string", value));
        expect(!TryParseDouble(L"not a number", value));
        expect(!TryParseDouble("NaN", value));
        expect(!TryParseDouble(L"-inf", value));
        expect(!TryParseDouble("1e -2", value));
        expect(!TryParseDouble("  ", value));
        expect(!TryParseDouble("+", value));
        expect(!TryParseDouble("1.2.3", value));
        expect(!TryParseDouble(L"1e+", value));
        expect(!TryParseDouble("1e2 seconds", value));
        expect(!TryParseDouble("1e309", value));
        expect(!TryParseDouble("1e-999", value));
    }

    static void Overflow_Int64()
    {
        std::string s = "27670116110564327422";  //0X26666,6666,6666,6666*0xa+2        		

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int64_Parse(s); })) << fatal;
    }

    static void Underflow_Int16_W()
    {
        std::wstring s;
        StringWriter(s).Write("{0}", (std::numeric_limits<std::int16_t>::min() - 1));

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int16_Parse(s); })) << fatal;
    }

    static void Overflow_Int16_W()
    {
        std::wstring s;
        StringWriter(s).Write("{0}", (std::numeric_limits<std::int16_t>::max() + 1));

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int16_Parse(s); })) << fatal;
    }

    static void Underflow_Int32_W()
    {
        std::wstring s;
        StringWriter(s).Write("{0}1", (std::numeric_limits<std::int32_t>::min()));

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int32_Parse(s); })) << fatal;
    }

    static void Overflow_Int32_W()
    {
        std::wstring s;
        StringWriter(s).Write("{0}1", (std::numeric_limits<std::int32_t>::max()));

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int32_Parse(s); })) << fatal;
    }

    static void Underflow_Int64_W()
    {
        std::wstring s;
        StringWriter(s).Write("{0}1", std::numeric_limits<std::int64_t>::min());

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int64_Parse(s); })) << fatal;
    }

    static void Overflow_Int64_W()
    {
        std::wstring s = L"27670116110564327422";  //0X26666,6666,6666,6666*0xa+2

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Int64_Parse(s); })) << fatal;
    }

    static const boost::ut::suite<"ParseTests"> tests = []
    {
        using boost::ut::operator""_test;
        "ParseTests/Smoke0"_test = Smoke0;
        "ParseTests/Smoke1"_test = Smoke1;
        "ParseTests/Smoke2"_test = Smoke2;
        "ParseTests/Smoke3"_test = Smoke3;
        "ParseTests/Smoke4"_test = Smoke4;
        "ParseTests/Smoke5"_test = Smoke5;
        "ParseTests/Smoke6"_test = Smoke6;
        "ParseTests/Smoke7"_test = Smoke7;
        "ParseTests/TryFromWStringError"_test = TryFromWStringError;
        "ParseTests/IntegralTextUsesDestinationSignedness"_test = []
        {
            std::int8_t small = 0;
            expect(StringUtility::TryFromWString(L"-128", small) && small == -128);
            expect(!StringUtility::TryFromWString(L"-129", small) && small == 0);
            expect(!StringUtility::TryFromWString(L"128", small) && small == 0);

            long long wide = 0;
            expect(StringUtility::TryFromWString(L"-9223372036854775808", wide));
            expect(wide == std::numeric_limits<long long>::min());

            int prefix = 0;
            expect(StringUtility::ParseIntegralString<int, false>::Try(L"24", prefix, 10) && prefix == 24);
            expect(!StringUtility::ParseIntegralString<int, false>::Try(L"-1", prefix, 10) && prefix == 0);
            expect(!StringUtility::ParseIntegralString<int, false>::Try(L"2147483648", prefix, 10) && prefix == 0);
        };
        "ParseTests/Underflow_Int16"_test = Underflow_Int16;
        "ParseTests/Overflow_Int16"_test = Overflow_Int16;
        "ParseTests/Underflow_Int32"_test = Underflow_Int32;
        "ParseTests/Overflow_Int32"_test = Overflow_Int32;
        "ParseTests/Underflow_Int64"_test = Underflow_Int64;
        "ParseTests/Int64Boundaries"_test = Int64Boundaries;
        "ParseTests/IntegerSyntax"_test = IntegerSyntax;
        "ParseTests/DecimalSyntax"_test = DecimalSyntax;
        "ParseTests/Overflow_Int64"_test = Overflow_Int64;
        "ParseTests/Underflow_Int16_W"_test = Underflow_Int16_W;
        "ParseTests/Overflow_Int16_W"_test = Overflow_Int16_W;
        "ParseTests/Underflow_Int32_W"_test = Underflow_Int32_W;
        "ParseTests/Overflow_Int32_W"_test = Overflow_Int32_W;
        "ParseTests/Underflow_Int64_W"_test = Underflow_Int64_W;
        "ParseTests/Overflow_Int64_W"_test = Overflow_Int64_W;
    };
    }
};
