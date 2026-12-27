// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Math.h"
#include "Common/StringLiteral.h"

#include <stdlib.h>

import boost.ut;
import opensf.common.formatting;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    Common::StringLiteral const TraceType("MathTests");
    namespace MathTests
    {

    static void RoundToTest()
    {
        double value = 1234.5678;
        double result = RoundTo(value, 2);
        expect(result == 1234.57) << fatal;

        value = 1234.5678;
        result = RoundTo(value, 4);
        expect(result == 1234.5678) << fatal;

        value = 1234;
        result = RoundTo(value, 0);
        expect(result == 1234) << fatal;

        value = 1234.5;
        result = RoundTo(value, 1);
        expect(result == 1234.5) << fatal;

        value = -45.67;
        result = RoundTo(value, 1);
        expect(result == -45.7) << fatal;

        value = -1.12;
        result = RoundTo(value, 1);
        expect(result == -1.1) << fatal;
    }

    static const boost::ut::suite<"MathTests"> tests = []
    {
        using boost::ut::operator""_test;
        "MathTests/RoundToTest"_test = RoundToTest;
    };
    }
};
