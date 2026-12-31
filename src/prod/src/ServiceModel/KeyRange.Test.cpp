// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/reliability/failover/KeyRange.h"

import std;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace ServiceModelTests
{
    using namespace Reliability;

    class KeyRangeTest
    {
    protected:
    };

    namespace KeyRangeTestSuite
    {
    struct Cases : KeyRangeTest
    {
        void KeyRangeWithOneElement();
        void KeyRangeIsInclusive();
        void KeyRangeWithTwoElements();
    };

    void Cases::KeyRangeWithOneElement()
    {
        KeyRange r(0, 0);
        expect(r.ContainsKey(0)) << "0" << fatal;
        expect(!(r.ContainsKey(1))) << "1" << fatal;
        expect(!(r.ContainsKey(-1))) << "-1" << fatal;
        expect(!(r.ContainsKey(std::numeric_limits<__int64>::min()))) << "min" << fatal;
        expect(!(r.ContainsKey(std::numeric_limits<__int64>::max()))) << "max" << fatal;
    }

    void Cases::KeyRangeIsInclusive()
    {
        KeyRange r(-2, 2);
        expect(r.ContainsKey(0)) << "0" << fatal;
        expect(r.ContainsKey(1)) << "1" << fatal;
        expect(r.ContainsKey(-1)) << "-1" << fatal;
        expect(r.ContainsKey(2)) << "2" << fatal;
        expect(r.ContainsKey(-2)) << "-2" << fatal;
        expect(!(r.ContainsKey(3))) << "3" << fatal;
        expect(!(r.ContainsKey(-3))) << "-3" << fatal;
        expect(!(r.ContainsKey(std::numeric_limits<__int64>::min()))) << "min" << fatal;
        expect(!(r.ContainsKey(std::numeric_limits<__int64>::max()))) << "max" << fatal;
    }

    void Cases::KeyRangeWithTwoElements()
    {
        KeyRange r(5, 6);
        expect(r.ContainsKey(5)) << "5" << fatal;
        expect(r.ContainsKey(6)) << "6" << fatal;
        expect(!(r.ContainsKey(4))) << "4" << fatal;
        expect(!(r.ContainsKey(7))) << "7" << fatal;
        expect(!(r.ContainsKey(std::numeric_limits<__int64>::min()))) << "min" << fatal;
        expect(!(r.ContainsKey(std::numeric_limits<__int64>::max()))) << "max" << fatal;
    }

    static const boost::ut::suite<"KeyRangeTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "KeyRangeTestSuite/KeyRangeWithOneElement"_test = [] { Cases().KeyRangeWithOneElement(); };
        "KeyRangeTestSuite/KeyRangeIsInclusive"_test = [] { Cases().KeyRangeIsInclusive(); };
        "KeyRangeTestSuite/KeyRangeWithTwoElements"_test = [] { Cases().KeyRangeWithTwoElements(); };
    };
    }
}
