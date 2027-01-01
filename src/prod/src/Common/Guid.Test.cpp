// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Guid.h"

import std;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{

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
        std::vector<std::byte> bytes;
        g1.ToBytes(bytes);
        expect(bytes.size() == 16u) << fatal;
        // KTL and SF store the UUID version and variant in raw byte order.
        expect((bytes[6] & std::byte{0xf0}) == std::byte{0x40});
        expect((bytes[8] & std::byte{0xc0}) == std::byte{0x80});
        expect(Guid(bytes) == g1);
        Guid g2;
        expect(Guid::TryParse(g1.ToString(), g2)) << fatal;
        expect(g1 == g2);
    }

    void Cases::ToString_Format_N_Success()
    {
        std::wstring expectedString(L"000007c300060010000102040810217f");

        Guid inputGuid(1987, 6, 16, 0, 1, 2, 4, 8, 16, 33, 127);
        std::wstring outputString = inputGuid.ToString('N');

        expect(expectedString == outputString) << fatal;
    }

    void Cases::ToString_Format_D_Success()
    {
        std::wstring expectedString(L"000007c3-0006-0010-0001-02040810217f");

        Guid inputGuid(1987, 6, 16, 0, 1, 2, 4, 8, 16, 33, 127);
        std::wstring outputString = inputGuid.ToString('D');

        expect(expectedString == outputString) << fatal;
    }

    static const boost::ut::suite<"GuidTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "GuidTestsSuite/ParsePreservesFieldsAndRejectsInvalidText"_test = []
        {
            Guid value;
            expect(Guid::TryParse(L"FEDCab98-7654-3210-8090-aBcDef012345", value)) << fatal;
            expect(value.AsGUID().Data1 == 0xfedcab98u);
            expect(value.AsGUID().Data2 == 0x7654 && value.AsGUID().Data3 == 0x3210);
            expect(value.ToStringA() == "fedcab98-7654-3210-8090-abcdef012345");
            expect(value.ToString() == L"fedcab98-7654-3210-8090-abcdef012345");
            auto original = value;
            for (auto invalid : {L"{fedcab98-7654-3210-8090-abcdef012345}", L"fedcab98765432108090abcdef012345",
                                 L"fedcab98_7654-3210-8090-abcdef012345", L"fedcab98-7654-3210-8090-abcdef01234g",
                                 L"fedcab98-7654-3210-8090-abcdef01234\u0135"})
            {
                expect(!Guid::TryParse(invalid, value));
                expect(value == original);
            }
        };
        "GuidTestsSuite/TestGuidSerializeDeserialize"_test = [] { Cases().TestGuidSerializeDeserialize(); };
        "GuidTestsSuite/ToString_Format_N_Success"_test = [] { Cases().ToString_Format_N_Success(); };
        "GuidTestsSuite/ToString_Format_D_Success"_test = [] { Cases().ToString_Format_D_Success(); };
    };
    }
}
