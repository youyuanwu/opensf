// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Guid.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    using namespace std;

    class GuidTests
    {
    };
    namespace GuidTestsSuite
    {
    struct Cases : GuidTests
    {
        void TestGuidSerializeDeserialize();
        void ToString_Format_N_Success();
        void ToString_Format_D_Success();
    };

    void Cases::TestGuidSerializeDeserialize()
    {
        Guid g1 = Guid::NewGuid();
        wstring str = g1.ToString();
        Guid g2;
        Guid::TryParse(str, g2);
        expect(g1.ToStringA() == g2.ToStringA()) << fatal;
    }

    void Cases::ToString_Format_N_Success()
    {
        wstring expectedString(L"000007c300060010000102040810217f");

        Guid inputGuid(1987, 6, 16, 0, 1, 2, 4, 8, 16, 33, 127);
        wstring outputString = inputGuid.ToString('N');

        expect(expectedString == outputString) << fatal;
    }

    void Cases::ToString_Format_D_Success()
    {
        wstring expectedString(L"000007c3-0006-0010-0001-02040810217f");

        Guid inputGuid(1987, 6, 16, 0, 1, 2, 4, 8, 16, 33, 127);
        wstring outputString = inputGuid.ToString('D');

        expect(expectedString == outputString) << fatal;
    }

    static const boost::ut::suite<"GuidTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "GuidTestsSuite/TestGuidSerializeDeserialize"_test = [] { Cases().TestGuidSerializeDeserialize(); };
        "GuidTestsSuite/ToString_Format_N_Success"_test = [] { Cases().ToString_Format_N_Success(); };
        "GuidTestsSuite/ToString_Format_D_Success"_test = [] { Cases().ToString_Format_D_Success(); };
    };
    }
}
