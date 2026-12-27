// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <system_error>

#include "AssertWF.h"

import boost.ut;
import opensf.common.formatting;

using boost::ut::expect;
using boost::ut::fatal;

#pragma warning (disable:4702)

namespace Common
{
    class AssertTests
    {
    };

    namespace AssertTestsSuite
    {
    struct Cases : AssertTests
    {
        void ThrowCodingErrorTest();
        void AssertTextFormattingTest();
    };

    void Cases::ThrowCodingErrorTest()
    {    
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { Assert::CodingError("A"); })) << fatal;
    }    

    void Cases::AssertTextFormattingTest()
    {
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        // Formatting cannot be validated during this test. Perhaps trace validation can properly test this.
        expect(boost::ut::throws<std::system_error>([&] { Common::Assert::CodingError("Text {0}, {1}, {2}", "D", "E", 7); })) << fatal;
    }

    static const boost::ut::suite<"AssertTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "AssertTestsSuite/ThrowCodingErrorTest"_test = [] { Cases().ThrowCodingErrorTest(); };
        "AssertTestsSuite/AssertTextFormattingTest"_test = [] { Cases().AssertTextFormattingTest(); };
    };
    }
}

#pragma warning (default:4702)
