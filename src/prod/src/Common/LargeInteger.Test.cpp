// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/LargeInteger.h"
#include "Common/BigInteger.h"
#include "Common/Stopwatch.h"
#include "Common/StopwatchTime.h"
#include "Common/TimeSpan.h"

#include "LargeInteger.Test.Constants.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    using namespace std;

    class LargeIntegerTests
    {
    };

    // TODO: Add Roundtrip Test for ToString and TryParse
    // TODO: Add Test for ToString - various numbers to ensure that padding works as expected
    // TODO: Add a test that verifies that we are really using Large Integer and let this test fail if SMALLINTEGER is defined

    // Tests to ensure that the constants defined in the LargeInteger class are correct.
    // It also tests the TryParse method.
    namespace LargeIntegerTestsSuite
    {
    struct Cases : LargeIntegerTests
    {
        void ConstantsAreCorrectTest();
        void ComparisonOperatrsAreCorrectTest();
        void MathematicalOperatrsAreCorrectTest();
        void ShiftOperatrsAreCorrectTest();
        void LogicalOperatrsAreCorrectTest();
        void IsSmallerPartTest();
        void MultiplicationIsCorrectTestRandom();
    };

    void Cases::ConstantsAreCorrectTest()
    {
        // Test for LargeInteger::MaxValue
        LargeIntegerTestConstants consts;
        LargeInteger maxFromString;
        bool retVal = LargeInteger::TryParse(L"ffffffffffffffffffffffffffffffff", maxFromString);

        expect(retVal) << fatal;
        expect(consts.MaxMax == maxFromString) << fatal;

        // Test for LargeInteger::Zero
        LargeInteger zeroFromString;
        retVal = LargeInteger::TryParse(L"0", zeroFromString);
        expect(retVal) << fatal;
        expect(consts.ZeroZero == zeroFromString) << fatal;

        // Test for LargeInteger::One
        LargeInteger oneFromString;
        retVal = LargeInteger::TryParse(L"1", oneFromString);
        expect(retVal) << fatal;
        expect(consts.ZeroOne == oneFromString) << fatal;
    }


    // Tests to ensure that the comparison operators are correct.
    void Cases::ComparisonOperatrsAreCorrectTest()
    {
        LargeIntegerTestConstants consts;

        expect(consts.MaxMax > consts.MaxZero) << fatal;
        expect(consts.MaxMax >= consts.MaxZero) << fatal;
        expect(consts.MaxMax > consts.ZeroMax) << fatal;
        expect(consts.MaxMax >= consts.ZeroMax) << fatal;
        expect(consts.MaxMax > consts.ZeroZero) << fatal;
        expect(consts.MaxMax >= consts.ZeroZero) << fatal;
        expect(consts.MaxMax == consts.MaxMax) << fatal;
        expect(consts.MaxMax <= consts.MaxMax) << fatal;
        expect(consts.MaxMax >= consts.MaxMax) << fatal;
        expect(consts.MaxMax > consts.Test1) << fatal;
        expect(consts.MaxMax >= consts.Test1) << fatal;
        expect(consts.MaxMax > consts.Test2) << fatal;
        expect(consts.MaxMax >= consts.Test2) << fatal;
        expect(consts.MaxMax > consts.Test3) << fatal;
        expect(consts.MaxMax >= consts.Test3) << fatal;

        expect(consts.Test3 > consts.MaxZero) << fatal;
        expect(consts.Test3 >= consts.MaxZero) << fatal;
        expect(consts.Test3 > consts.ZeroMax) << fatal;
        expect(consts.Test3 >= consts.ZeroMax) << fatal;
        expect(consts.Test3 > consts.ZeroZero) << fatal;
        expect(consts.Test3 >= consts.ZeroZero) << fatal;
        expect(consts.Test3 == consts.Test3) << fatal;
        expect(consts.Test3 <= consts.Test3) << fatal;
        expect(consts.Test3 >= consts.Test3) << fatal;
        expect(consts.Test3 > consts.Test1) << fatal;
        expect(consts.Test3 >= consts.Test1) << fatal;
        expect(consts.Test3 > consts.Test2) << fatal;
        expect(consts.Test3 >= consts.Test2) << fatal;
        expect(consts.Test3 <= consts.MaxMax) << fatal;
        expect(consts.Test3 < consts.MaxMax) << fatal;

        expect(consts.MaxZero <= consts.MaxZero) << fatal;
        expect(consts.MaxZero == consts.MaxZero) << fatal;
        expect(consts.MaxZero >= consts.MaxZero) << fatal;
        expect(consts.MaxZero > consts.ZeroMax) << fatal;
        expect(consts.MaxZero >= consts.ZeroMax) << fatal;
        expect(consts.MaxZero > consts.ZeroZero) << fatal;
        expect(consts.MaxZero >= consts.ZeroZero) << fatal;
        expect(consts.MaxZero <= consts.Test3) << fatal;
        expect(consts.MaxZero < consts.Test3) << fatal;
        expect(consts.MaxZero > consts.Test1) << fatal;
        expect(consts.MaxZero >= consts.Test1) << fatal;
        expect(consts.MaxZero > consts.Test2) << fatal;
        expect(consts.MaxZero >= consts.Test2) << fatal;
        expect(consts.MaxZero <= consts.MaxMax) << fatal;

        expect(consts.Test2 <= consts.MaxZero) << fatal;
        expect(consts.Test2 < consts.MaxZero) << fatal;
        expect(consts.Test2 > consts.ZeroMax) << fatal;
        expect(consts.Test2 >= consts.ZeroMax) << fatal;
        expect(consts.Test2 > consts.ZeroZero) << fatal;
        expect(consts.Test2 >= consts.ZeroZero) << fatal;
        expect(consts.Test2 == consts.Test2) << fatal;
        expect(consts.Test2 <= consts.Test2) << fatal;
        expect(consts.Test2 >= consts.Test2) << fatal;
        expect(consts.Test2 > consts.Test1) << fatal;
        expect(consts.Test2 >= consts.Test1) << fatal;
        expect(consts.Test2 <= consts.Test3) << fatal;
        expect(consts.Test2 < consts.Test3) << fatal;
        expect(consts.Test2 <= consts.MaxMax) << fatal;
        expect(consts.Test2 < consts.MaxMax) << fatal;

        expect(consts.ZeroMax <= consts.MaxZero) << fatal;
        expect(consts.ZeroMax < consts.MaxZero) << fatal;
        expect(consts.ZeroMax == consts.ZeroMax) << fatal;
        expect(consts.ZeroMax <= consts.ZeroMax) << fatal;
        expect(consts.ZeroMax >= consts.ZeroMax) << fatal;
        expect(consts.ZeroMax > consts.ZeroZero) << fatal;
        expect(consts.ZeroMax <= consts.Test3) << fatal;
        expect(consts.ZeroMax < consts.Test3) << fatal;
        expect(consts.ZeroMax <= consts.Test2) << fatal;
        expect(consts.ZeroMax < consts.Test2) << fatal;
        expect(consts.ZeroMax > consts.Test1) << fatal;
        expect(consts.ZeroMax >= consts.Test1) << fatal;
        expect(consts.ZeroMax <= consts.MaxMax) << fatal;
        expect(consts.ZeroMax < consts.MaxMax) << fatal;

        expect(consts.Test1 <= consts.MaxZero) << fatal;
        expect(consts.Test1 < consts.MaxZero) << fatal;
        expect(consts.Test1 <= consts.ZeroMax) << fatal;
        expect(consts.Test1 < consts.ZeroMax) << fatal;
        expect(consts.Test1 > consts.ZeroZero) << fatal;
        expect(consts.Test1 >= consts.ZeroZero) << fatal;
        expect(consts.Test1 == consts.Test1) << fatal;
        expect(consts.Test1 <= consts.Test1) << fatal;
        expect(consts.Test1 >= consts.Test1) << fatal;
        expect(consts.Test1 <= consts.Test2) << fatal;
        expect(consts.Test1 < consts.Test2) << fatal;
        expect(consts.Test1 <= consts.Test3) << fatal;
        expect(consts.Test1 < consts.Test3) << fatal;
        expect(consts.Test1 <= consts.MaxMax) << fatal;
        expect(consts.Test1 < consts.MaxMax) << fatal;

        expect(consts.ZeroZero <= consts.MaxZero) << fatal;
        expect(consts.ZeroZero < consts.MaxZero) << fatal;
        expect(consts.ZeroZero <= consts.ZeroMax) << fatal;
        expect(consts.ZeroZero < consts.ZeroMax) << fatal;
        expect(consts.ZeroZero == consts.ZeroZero) << fatal;
        expect(consts.ZeroZero >= consts.ZeroZero) << fatal;
        expect(consts.ZeroZero <= consts.ZeroZero) << fatal;
        expect(consts.ZeroZero <= consts.Test3) << fatal;
        expect(consts.ZeroZero < consts.Test3) << fatal;
        expect(consts.ZeroZero <= consts.Test2) << fatal;
        expect(consts.ZeroZero < consts.Test2) << fatal;
        expect(consts.ZeroZero <= consts.Test1) << fatal;
        expect(consts.ZeroZero < consts.Test1) << fatal;
        expect(consts.ZeroZero <= consts.MaxMax) << fatal;
        expect(consts.ZeroZero < consts.MaxMax) << fatal;
    }

    // Tests to ensure that the mathematical operators are correct.
    void Cases::MathematicalOperatrsAreCorrectTest()
    {
        LargeIntegerTestConstants consts;
        LargeInteger temp = consts.MaxMax;
        expect(temp++ == consts.MaxMax) << fatal;
        expect(temp == consts.MaxMaxPOne) << fatal;
        temp = consts.MaxMax;
        expect(++temp == consts.MaxMaxPOne) << fatal;
        temp = consts.MaxMax;
        expect(temp-- == consts.MaxMax) << fatal;
        expect(temp == consts.MaxMaxMOne) << fatal;
        temp = consts.MaxMax;
        expect(--temp == consts.MaxMaxMOne) << fatal;

        temp = consts.Test3;
        expect(temp++ == consts.Test3) << fatal;
        expect(temp == consts.Test3POne) << fatal;
        temp = consts.Test3;
        expect(++temp == consts.Test3POne) << fatal;
        temp = consts.Test3;
        expect(temp-- == consts.Test3) << fatal;
        expect(temp == consts.Test3MOne) << fatal;
        temp = consts.Test3;
        expect(--temp == consts.Test3MOne) << fatal;

        temp = consts.MaxZero;
        expect(temp++ == consts.MaxZero) << fatal;
        expect(temp == consts.MaxZeroPOne) << fatal;
        temp = consts.MaxZero;
        expect(++temp == consts.MaxZeroPOne) << fatal;
        temp = consts.MaxZero;
        expect(temp-- == consts.MaxZero) << fatal;
        expect(temp == consts.MaxZeroMOne) << fatal;
        temp = consts.MaxZero;
        expect(--temp == consts.MaxZeroMOne) << fatal;

        temp = consts.Test2;
        expect(temp++ == consts.Test2) << fatal;
        expect(temp == consts.Test2POne) << fatal;
        temp = consts.Test2;
        expect(++temp == consts.Test2POne) << fatal;
        temp = consts.Test2;
        expect(temp-- == consts.Test2) << fatal;
        expect(temp == consts.Test2MOne) << fatal;
        temp = consts.Test2;
        expect(--temp == consts.Test2MOne) << fatal;

        temp = consts.ZeroMax;
        expect(temp++ == consts.ZeroMax) << fatal;
        expect(temp == consts.ZeroMaxPOne) << fatal;
        temp = consts.ZeroMax;
        expect(++temp == consts.ZeroMaxPOne) << fatal;
        temp = consts.ZeroMax;
        expect(temp-- == consts.ZeroMax) << fatal;
        expect(temp == consts.ZeroMaxMOne) << fatal;
        temp = consts.ZeroMax;
        expect(--temp == consts.ZeroMaxMOne) << fatal;

        temp = consts.Test1;
        expect(temp++ == consts.Test1) << fatal;
        expect(temp == consts.Test1POne) << fatal;
        temp = consts.Test1;
        expect(++temp == consts.Test1POne) << fatal;
        temp = consts.Test1;
        expect(temp-- == consts.Test1) << fatal;
        expect(temp == consts.Test1MOne) << fatal;
        temp = consts.Test1;
        expect(--temp == consts.Test1MOne) << fatal;

        temp = consts.ZeroZero;
        expect(temp++ == consts.ZeroZero) << fatal;
        expect(temp == consts.ZeroZeroPOne) << fatal;
        temp = consts.ZeroZero;
        expect(++temp == consts.ZeroZeroPOne) << fatal;
        temp = consts.ZeroZero;
        expect(temp-- == consts.ZeroZero) << fatal;
        expect(temp == consts.ZeroZeroMOne) << fatal;
        temp = consts.ZeroZero;
        expect(--temp == consts.ZeroZeroMOne) << fatal;

        expect(consts.MaxMax + consts.F == consts.MaxMaxPF) << fatal;
        expect(consts.Test3 + consts.F == consts.Test3PF) << fatal;
        expect(consts.MaxZero + consts.F == consts.MaxZeroPF) << fatal;
        expect(consts.Test2 + consts.F == consts.Test2PF) << fatal;
        expect(consts.ZeroMax + consts.F == consts.ZeroMaxPF) << fatal;
        expect(consts.Test1 + consts.F == consts.Test1PF) << fatal;
        expect(consts.ZeroZero + consts.F == consts.ZeroZeroPF) << fatal;

        temp = consts.MaxMax;
        temp += consts.F;
        expect(temp == consts.MaxMaxPF) << fatal;
        temp = consts.Test3;
        temp += consts.F;
        expect(temp == consts.Test3PF) << fatal;
        temp = consts.MaxZero;
        temp += consts.F;
        expect(temp == consts.MaxZeroPF) << fatal;
        temp = consts.Test2;
        temp += consts.F;
        expect(temp == consts.Test2PF) << fatal;
        temp = consts.ZeroMax;
        temp += consts.F;
        expect(temp == consts.ZeroMaxPF) << fatal;
        temp = consts.Test1;
        temp += consts.F;
        expect(temp == consts.Test1PF) << fatal;
        temp = consts.ZeroZero;
        temp += consts.F;
        expect(temp == consts.ZeroZeroPF) << fatal;

        expect(consts.MaxMax * consts.F == consts.MaxMaxTF) << fatal;
        expect(consts.Test3 * consts.F == consts.Test3TF) << fatal;
        expect(consts.MaxZero * consts.F == consts.MaxZeroTF) << fatal;
        expect(consts.Test2 * consts.F == consts.Test2TF) << fatal;
        expect(consts.ZeroMax * consts.F == consts.ZeroMaxTF) << fatal;
        expect(consts.Test1 * consts.F == consts.Test1TF) << fatal;
        expect(consts.ZeroZero * consts.F == consts.ZeroZeroTF) << fatal;
        expect(consts.ZeroOne * consts.F == consts.ZeroOneTF) << fatal;
        expect(consts.Test2 * consts.Test3 == consts.Test3 * consts.Test2) << fatal;
        expect(consts.Test1 * (consts.Test2 * consts.Test3) == (consts.Test1 * consts.Test2) * consts.Test3) << fatal;
        expect(consts.Test1 * (consts.Test2 + consts.Test3) == consts.Test1 * consts.Test2 + consts.Test1 * consts.Test3) << fatal;
    }

    // Tests to ensure that the shift operators are correct.
    void Cases::ShiftOperatrsAreCorrectTest()
    {
        LargeIntegerTestConstants consts;
        expect(consts.MaxMax << 4 == consts.MaxMaxL4) << fatal;
        expect(consts.Test3 << 4 == consts.Test3L4) << fatal;
        expect(consts.MaxZero << 4 == consts.MaxZeroL4) << fatal;
        expect(consts.Test2 << 4 == consts.Test2L4) << fatal;
        expect(consts.ZeroMax << 4 == consts.ZeroMaxL4) << fatal;
        expect(consts.Test1 << 4 == consts.Test1L4) << fatal;
        expect(consts.ZeroZero << 4 == consts.ZeroZeroL4) << fatal;
        expect(consts.MaxMax >> 4 == consts.MaxMaxR4) << fatal;
        expect(consts.Test3 >> 4 == consts.Test3R4) << fatal;
        expect(consts.MaxZero >> 4 == consts.MaxZeroR4) << fatal;
        expect(consts.Test2 >> 4 == consts.Test2R4) << fatal;
        expect(consts.ZeroMax >> 4 == consts.ZeroMaxR4) << fatal;
        expect(consts.Test1 >> 4 == consts.Test1R4) << fatal;
        expect(consts.ZeroZero >> 4 == consts.ZeroZeroR4) << fatal;

        LargeInteger temp = consts.MaxMax;
        temp <<= 4;
        expect(temp == consts.MaxMaxL4) << fatal;
        temp = consts.Test3;
        temp <<= 4;
        expect(temp == consts.Test3L4) << fatal;
        temp = consts.MaxZero;
        temp <<= 4;
        expect(temp == consts.MaxZeroL4) << fatal;
        temp = consts.Test2;
        temp <<= 4;
        expect(temp == consts.Test2L4) << fatal;
        temp = consts.ZeroMax;
        temp <<= 4;
        expect(temp == consts.ZeroMaxL4) << fatal;
        temp = consts.Test1;
        temp <<= 4;
        expect(temp == consts.Test1L4) << fatal;
        temp = consts.ZeroZero;
        temp <<= 4;
        expect(temp == consts.ZeroZeroL4) << fatal;
        temp = consts.MaxMax;
        temp >>= 4;
        expect(temp == consts.MaxMaxR4) << fatal;
        temp = consts.Test3;
        temp >>= 4;
        expect(temp == consts.Test3R4) << fatal;
        temp = consts.MaxZero;
        temp >>= 4;
        expect(temp == consts.MaxZeroR4) << fatal;
        temp = consts.Test2;
        temp >>= 4;
        expect(temp == consts.Test2R4) << fatal;
        temp = consts.ZeroMax;
        temp >>= 4;
        expect(temp == consts.ZeroMaxR4) << fatal;
        temp = consts.Test1;
        temp >>= 4;
        expect(temp == consts.Test1R4) << fatal;
        temp = consts.ZeroZero;
        temp >>= 4;
        expect(temp == consts.ZeroZeroR4) << fatal;
    }

    // Tests to ensure that the logical operators are correct.
    void Cases::LogicalOperatrsAreCorrectTest()
    {
        LargeIntegerTestConstants consts;

        expect((consts.MaxMax & consts.MaxMax) == consts.MaxMax) << fatal;
        expect((consts.MaxMax & consts.MaxZero) == consts.MaxZero) << fatal;
        expect((consts.MaxMax & consts.ZeroMax) == consts.ZeroMax) << fatal;
        expect((consts.MaxMax & consts.ZeroZero) == consts.ZeroZero) << fatal;
        expect((consts.MaxMax & consts.Test1) == consts.Test1) << fatal;
        expect((consts.MaxMax & consts.Test2) == consts.Test2) << fatal;
        expect((consts.MaxMax & consts.Test3) == consts.Test3) << fatal;

        expect((consts.Test1 & consts.MaxZero) == consts.Test1AndMaxZero) << fatal;
        expect((consts.Test1 & consts.ZeroMax) == consts.Test1AndZeroMax) << fatal;
        expect((consts.Test1 & consts.ZeroZero) == consts.ZeroZero) << fatal;
        expect((consts.Test1 & consts.Test1) == consts.Test1) << fatal;
        expect((consts.Test1 & consts.Test2) == consts.Test1AndTest2) << fatal;
        expect((consts.Test1 & consts.Test3) == consts.Test1AndTest3) << fatal;

        expect((consts.MaxZero & consts.MaxZero) == consts.MaxZero) << fatal;
        expect((consts.MaxZero & consts.ZeroMax) == consts.ZeroZero) << fatal;
        expect((consts.MaxZero & consts.ZeroZero) == consts.ZeroZero) << fatal;
        expect((consts.MaxZero & consts.Test2) == consts.Test2AndMaxZero) << fatal;
        expect((consts.MaxZero & consts.Test3) == consts.Test3AndMaxZero) << fatal;

        expect((consts.ZeroMax & consts.ZeroMax) == consts.ZeroMax) << fatal;
        expect((consts.ZeroMax & consts.ZeroZero) == consts.ZeroZero) << fatal;
        expect((consts.ZeroMax & consts.Test2) == consts.Test2AndZeroMax) << fatal;
        expect((consts.ZeroMax & consts.Test3) == consts.Test3AndZeroMax) << fatal;

        expect((consts.ZeroZero & consts.ZeroZero) == consts.ZeroZero) << fatal;
        expect((consts.ZeroZero & consts.Test2) == consts.ZeroZero) << fatal;
        expect((consts.ZeroZero & consts.Test3) == consts.ZeroZero) << fatal;

        expect((consts.Test2 & consts.Test2) == consts.Test2) << fatal;
        expect((consts.Test2 & consts.Test3) == consts.Test2AndTest3) << fatal;

        expect((consts.Test3 & consts.Test3) == consts.Test3) << fatal;

        expect((consts.MaxMax | consts.MaxMax) == consts.MaxMax) << fatal;
        expect((consts.MaxMax | consts.MaxZero) == consts.MaxMax) << fatal;
        expect((consts.MaxMax | consts.ZeroMax) == consts.MaxMax) << fatal;
        expect((consts.MaxMax | consts.ZeroZero) == consts.MaxMax) << fatal;
        expect((consts.MaxMax | consts.Test1) == consts.MaxMax) << fatal;
        expect((consts.MaxMax | consts.Test2) == consts.MaxMax) << fatal;
        expect((consts.MaxMax | consts.Test3) == consts.MaxMax) << fatal;

        expect((consts.Test1 | consts.MaxZero) == consts.Test1OrMaxZero) << fatal;
        expect((consts.Test1 | consts.ZeroMax) == consts.Test1OrZeroMax) << fatal;
        expect((consts.Test1 | consts.ZeroZero) == consts.Test1) << fatal;
        expect((consts.Test1 | consts.Test1) == consts.Test1) << fatal;
        expect((consts.Test1 | consts.Test2) == consts.Test1OrTest2) << fatal;
        expect((consts.Test1 | consts.Test3) == consts.Test1OrTest3) << fatal;

        expect((consts.MaxZero | consts.MaxZero) == consts.MaxZero) << fatal;
        expect((consts.MaxZero | consts.ZeroMax) == consts.MaxMax) << fatal;
        expect((consts.MaxZero | consts.ZeroZero) == consts.MaxZero) << fatal;
        expect((consts.MaxZero | consts.Test2) == consts.Test2OrMaxZero) << fatal;
        expect((consts.MaxZero | consts.Test3) == consts.Test3OrMaxZero) << fatal;

        expect((consts.ZeroMax | consts.ZeroMax) == consts.ZeroMax) << fatal;
        expect((consts.ZeroMax | consts.ZeroZero) == consts.ZeroMax) << fatal;
        expect((consts.ZeroMax | consts.Test2) == consts.Test2OrZeroMax) << fatal;
        expect((consts.ZeroMax | consts.Test3) == consts.Test3OrZeroMax) << fatal;

        expect((consts.ZeroZero | consts.ZeroZero) == consts.ZeroZero) << fatal;
        expect((consts.ZeroZero | consts.Test2) == consts.Test2) << fatal;
        expect((consts.ZeroZero | consts.Test3) == consts.Test3) << fatal;

        expect((consts.Test2 | consts.Test2) == consts.Test2) << fatal;
        expect((consts.Test2 | consts.Test3) == consts.Test2OrTest3) << fatal;

        expect((consts.Test3 | consts.Test3) == consts.Test3) << fatal;

        LargeInteger temp = consts.MaxMax;
        temp &= consts.MaxMax;
        expect(temp == consts.MaxMax) << fatal;
        temp = consts.MaxMax;
        temp &= consts.MaxZero;
        expect(temp == consts.MaxZero) << fatal;
        temp = consts.MaxMax;
        temp &= consts.ZeroMax;
        expect(temp == consts.ZeroMax) << fatal;
        temp = consts.MaxMax;
        temp &= consts.ZeroZero;
        expect(temp == consts.ZeroZero) << fatal;
        temp = consts.MaxMax;
        temp &= consts.Test1;
        expect(temp == consts.Test1) << fatal;
        temp = consts.MaxMax;
        temp &= consts.Test2;
        expect(temp == consts.Test2) << fatal;
        temp = consts.MaxMax;
        temp &= consts.Test3;
        expect(temp == consts.Test3) << fatal;

        temp = consts.Test1;
        temp &= consts.MaxZero;
        expect(temp == consts.Test1AndMaxZero) << fatal;
        temp = consts.Test1;
        temp &= consts.ZeroMax;
        expect(temp == consts.Test1AndZeroMax) << fatal;
        temp = consts.Test1;
        temp &= consts.ZeroZero;
        expect(temp == consts.ZeroZero) << fatal;
        temp = consts.Test1;
        temp &= consts.Test1;
        expect(temp == consts.Test1) << fatal;
        temp = consts.Test1;
        temp &= consts.Test2;
        expect(temp == consts.Test1AndTest2) << fatal;
        temp = consts.Test1;
        temp &= consts.Test3;
        expect(temp == consts.Test1AndTest3) << fatal;

        temp = consts.MaxZero;
        temp &= consts.MaxZero;
        expect(temp == consts.MaxZero) << fatal;
        temp = consts.MaxZero;
        temp &= consts.ZeroMax;
        expect(temp == consts.ZeroZero) << fatal;
        temp = consts.MaxZero;
        temp &= consts.ZeroZero;
        expect(temp == consts.ZeroZero) << fatal;
        temp = consts.MaxZero;
        temp &= consts.Test2;
        expect(temp == consts.Test2AndMaxZero) << fatal;
        temp = consts.MaxZero;
        temp &= consts.Test3;
        expect(temp == consts.Test3AndMaxZero) << fatal;

        temp = consts.ZeroMax;
        temp &= consts.ZeroMax;
        expect(temp == consts.ZeroMax) << fatal;
        temp = consts.ZeroMax;
        temp &= consts.ZeroZero;
        expect(temp == consts.ZeroZero) << fatal;
        temp = consts.ZeroMax;
        temp &= consts.Test2;
        expect(temp == consts.Test2AndZeroMax) << fatal;
        temp = consts.ZeroMax;
        temp &= consts.Test3;
        expect(temp == consts.Test3AndZeroMax) << fatal;

        temp = consts.ZeroZero;
        temp &= consts.ZeroZero;
        expect(temp == consts.ZeroZero) << fatal;
        temp = consts.ZeroZero;
        temp &= consts.ZeroZero;
        expect(temp == consts.ZeroZero) << fatal;
        temp = consts.ZeroZero;
        temp &= consts.ZeroZero;
        expect(temp == consts.ZeroZero) << fatal;

        temp = consts.Test2;
        temp &= consts.Test2;
        expect(temp == consts.Test2) << fatal;
        temp = consts.Test2;
        temp &= consts.Test3;
        expect(temp == consts.Test2AndTest3) << fatal;

        temp = consts.Test3;
        temp &= consts.Test3;
        expect(temp == consts.Test3) << fatal;

        temp = consts.MaxMax;
        temp |= consts.MaxMax;
        expect(temp == consts.MaxMax) << fatal;
        temp = consts.MaxMax;
        temp |= consts.MaxZero;
        expect(temp == consts.MaxMax) << fatal;
        temp = consts.MaxMax;
        temp |= consts.MaxZero;
        expect(temp == consts.MaxMax) << fatal;
        temp = consts.MaxMax;
        temp |= consts.ZeroZero;
        expect(temp == consts.MaxMax) << fatal;
        temp = consts.MaxMax;
        temp |= consts.Test1;
        expect(temp == consts.MaxMax) << fatal;
        temp = consts.MaxMax;
        temp |= consts.Test2;
        expect(temp == consts.MaxMax) << fatal;
        temp = consts.MaxMax;
        temp |= consts.Test3;
        expect(temp == consts.MaxMax) << fatal;

        temp = consts.Test1;
        temp |= consts.MaxZero;
        expect(temp == consts.Test1OrMaxZero) << fatal;
        temp = consts.Test1;
        temp |= consts.ZeroMax;
        expect(temp == consts.Test1OrZeroMax) << fatal;
        temp = consts.Test1;
        temp |= consts.ZeroZero;
        expect(temp == consts.Test1) << fatal;
        temp = consts.Test1;
        temp |= consts.Test1;
        expect(temp == consts.Test1) << fatal;
        temp = consts.Test1;
        temp |= consts.Test2;
        expect(temp == consts.Test1OrTest2) << fatal;
        temp = consts.Test1;
        temp |= consts.Test3;
        expect(temp == consts.Test1OrTest3) << fatal;

        temp = consts.MaxZero;
        temp |= consts.MaxZero;
        expect(temp == consts.MaxZero) << fatal;
        temp = consts.MaxZero;
        temp |= consts.ZeroMax;
        expect(temp == consts.MaxMax) << fatal;
        temp = consts.MaxZero;
        temp |= consts.ZeroZero;
        expect(temp == consts.MaxZero) << fatal;
        temp = consts.MaxZero;
        temp |= consts.Test2;
        expect(temp == consts.Test2OrMaxZero) << fatal;
        temp = consts.MaxZero;
        temp |= consts.Test3;
        expect(temp == consts.Test3OrMaxZero) << fatal;

        temp = consts.ZeroMax;
        temp |= consts.ZeroMax;
        expect(temp == consts.ZeroMax) << fatal;
        temp = consts.ZeroMax;
        temp |= consts.ZeroZero;
        expect(temp == consts.ZeroMax) << fatal;
        temp = consts.ZeroMax;
        temp |= consts.Test2;
        expect(temp == consts.Test2OrZeroMax) << fatal;
        temp = consts.ZeroMax;
        temp |= consts.Test3;
        expect(temp == consts.Test3OrZeroMax) << fatal;

        temp = consts.ZeroZero;
        temp |= consts.ZeroZero;
        expect(temp == consts.ZeroZero) << fatal;
        temp = consts.ZeroZero;
        temp |= consts.Test2;
        expect(temp == consts.Test2) << fatal;
        temp = consts.ZeroZero;
        temp |= consts.Test3;
        expect(temp == consts.Test3) << fatal;

        temp = consts.Test2;
        temp |= consts.Test2;
        expect(temp == consts.Test2) << fatal;
        temp = consts.Test2;
        temp |= consts.Test3;
        expect(temp == consts.Test2OrTest3) << fatal;

        temp = consts.Test3;
        temp |= consts.Test3;
        expect(temp == consts.Test3) << fatal;
    }

    // Tests to ensure that the IsSmallerPart function is correct.
    void Cases::IsSmallerPartTest()
    {
        LargeIntegerTestConstants consts;
        expect(!consts.MaxMax.IsSmallerPart()) << fatal;
        expect(consts.ZeroMax.IsSmallerPart()) << fatal;
        expect(!consts.MaxZero.IsSmallerPart()) << fatal;
        expect(consts.ZeroZero.IsSmallerPart()) << fatal;
    }

    // Tests if multiplication is correct by comparing against products of random multi-word integers
    void Cases::MultiplicationIsCorrectTestRandom()
    {
        StopwatchTime stopwatchTime(Stopwatch::Now() + TimeSpan::FromMilliseconds(100));
        TimeSpan remain = stopwatchTime.RemainingDuration();
        bool matched = true;
        while (remain > TimeSpan::Zero)
        {
            auto x = BigInteger::RandomBigInteger_();
            auto y = BigInteger::RandomBigInteger_();

            auto a = x.ToLargeInteger();
            a *= y.ToLargeInteger();

            x *= y;

            matched = (x.ToLargeInteger() == a);
            if (!matched) break;

            remain = stopwatchTime.RemainingDuration();
        }

        expect(matched) << fatal;
    }

    static const boost::ut::suite<"LargeIntegerTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "LargeIntegerTestsSuite/ConstantsAreCorrectTest"_test = [] { Cases().ConstantsAreCorrectTest(); };
        "LargeIntegerTestsSuite/ComparisonOperatrsAreCorrectTest"_test = [] { Cases().ComparisonOperatrsAreCorrectTest(); };
        "LargeIntegerTestsSuite/MathematicalOperatrsAreCorrectTest"_test = [] { Cases().MathematicalOperatrsAreCorrectTest(); };
        "LargeIntegerTestsSuite/ShiftOperatrsAreCorrectTest"_test = [] { Cases().ShiftOperatrsAreCorrectTest(); };
        "LargeIntegerTestsSuite/LogicalOperatrsAreCorrectTest"_test = [] { Cases().LogicalOperatrsAreCorrectTest(); };
        "LargeIntegerTestsSuite/IsSmallerPartTest"_test = [] { Cases().IsSmallerPartTest(); };
        "LargeIntegerTestsSuite/MultiplicationIsCorrectTestRandom"_test = [] { Cases().MultiplicationIsCorrectTestRandom(); };
    };
    }
}
