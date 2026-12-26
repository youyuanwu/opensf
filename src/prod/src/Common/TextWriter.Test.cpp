// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/IntegerTypes.h"
#include "Common/LogLevel.h"
#include "Common/TraceEventContext.h"

#include <boost/test/unit_test.hpp>

import std;
import opensf.common.formatting;

int CopyCount = 0;

//namespace Common
//{
    class TestTextWriter
    {
    public:
        //TEST_CLASS(TestTextWriter)

        //TEST_METHOD(SmokeTest)

    public:
        class Foo
        {
        public:
            Foo(int id)
                : id_(id)
            {
            }

            Foo(Foo const & rhs)
                : id_(rhs.id_)
            {
                CopyCount++;
            }

            Foo & Foo::operator = (Foo const & rhs)
            {
                id_ = rhs.id_;
                CopyCount++;
                return *this;
            }

            void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
            {
                w.Write("Foo: {0}", id_);
            }

        private:
            int id_;
        };
    };

    BOOST_FIXTURE_TEST_SUITE(Common, TestTextWriter)

    BOOST_AUTO_TEST_CASE(SmokeTest)
    {
        unsigned char b = 137;
        std::wstring result = wformatString("{0:04x}", b);
        BOOST_REQUIRE(result == L"0089");
        result = wformatString("{0}", b);
        BOOST_REQUIRE(result == L"137");
        Foo f(123);
        result = wformatString("{0} {1}", f);
        BOOST_REQUIRE(result == L"Foo: 123 >> 1 ** insert index too big <<");
        BOOST_REQUIRE(CopyCount == 0);
    }

    BOOST_AUTO_TEST_CASE(FormatEnumThroughImportedWriter)
    {
        std::string text;
        StringWriterA writer(text);
        writer.Write("{0}:{1}", LogLevel::Warning, 42);
        BOOST_REQUIRE(text == "Warning :42");
    }

    BOOST_AUTO_TEST_CASE(FormatImportedStandardContainer)
    {
        std::vector<std::wstring> values{L"one", L"two"};
        BOOST_REQUIRE(wformatString("{0}", values) == L"(one two)");
    }

    BOOST_AUTO_TEST_CASE(FormatBorrowedTextWithStandardArguments)
    {
        Foo value(17);
        int const copies = CopyCount;
        auto text = std::format("{:>9} {:04x} {}", opensf::as_text(value), 42,
            opensf::as_text(L"\u03a9\U0001f30d"));
        BOOST_REQUIRE(text == "  Foo: 17 002a \u03a9\U0001f30d");
        BOOST_REQUIRE(CopyCount == copies);
    }

    BOOST_AUTO_TEST_CASE(FormatOnlySuppliedArguments)
    {
        BOOST_REQUIRE(formatString("{14}/{0}/{14}", 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14)
            == "14/0/14");
        Foo value(17);
        int const copies = CopyCount;
        BOOST_REQUIRE(wformatString(L"{1}: {0} {0}", value, L"item") == L"item: Foo: 17 Foo: 17");
        BOOST_REQUIRE(CopyCount == copies);
        BOOST_REQUIRE(formatString("{0} {2}", 1, 2) == "1 >> 2 ** insert index too big <<");
    }

    BOOST_AUTO_TEST_CASE(FormatFullWidthIntegers)
    {
        auto const min = std::numeric_limits<int64>::min();
        auto const max = std::numeric_limits<uint64>::max();
        BOOST_REQUIRE(formatString("{0} {1}", min, max) == "-9223372036854775808 18446744073709551615");
        BOOST_REQUIRE(formatString("{0:B}", max) == "b'" + std::string(64, '1') + "'");
        BOOST_REQUIRE(formatString("{0:B}", min) == "b'-1" + std::string(63, '0') + "'");
        BOOST_REQUIRE(formatString("{0,08:X} {1:04x} {2:x}", 0xabcd, 0, -1) == "0000ABCD 0000 ffffffffffffffff");
        BOOST_REQUIRE(formatString("{0:05B} {1:4d} {1:04d}", 5, -7) == "b'00101'   -7 00-7");
    }

    BOOST_AUTO_TEST_CASE(TraceContextCorrelatesChildEvents)
    {
        struct Child
        {
            std::vector<uint16> & ids;
            void WriteToEtw(uint16 id) const { ids.push_back(id); }
        };

        std::vector<uint16> ids;
        TraceEventContext context(2);
        context.Write(Child{ids});
        context.Write(std::vector<Child>{{ids}, {ids}});

        BOOST_REQUIRE(ids.size() == 3);
        auto fields = context.GetEvents();
        for (int i = 0; i < 2; ++i)
        {
            uint16 id;
            BOOST_REQUIRE(fields[i].Size == sizeof(id));
            std::memcpy(&id, reinterpret_cast<void const *>(fields[i].Ptr), sizeof(id));
            BOOST_REQUIRE(id == ids[i]);
            BOOST_REQUIRE((id & 0xff) == i + 1);
        }
        BOOST_REQUIRE(ids[1] == ids[2]);
    }

    BOOST_AUTO_TEST_CASE(TraceContextIncludesWideStringTerminator)
    {
        TraceEventContext context(2);
        wchar_t const * missing = nullptr;
        wchar_t const * text = L"A\u03a9";
        wchar_t const * empty = L"";
        context.Write(missing);
        context.Write(text);
        context.Write(empty);

        auto fields = context.GetEvents();
        BOOST_REQUIRE(reinterpret_cast<void const *>(fields[0].Ptr) == text);
        BOOST_REQUIRE(fields[0].Size == 6);
        BOOST_REQUIRE(fields[1].Size == 2);
    }

    BOOST_AUTO_TEST_SUITE_END()
//}
