// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ActivityType.h"
#include "Common/Global.h"
#include "Common/LogLevel.h"
#include "Common/TimeSpan.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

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

    namespace Common
    {
    struct Cases : TestTextWriter
    {
        void SmokeTest();
        void FormatEnumThroughImportedWriter();
        void FormatImportedStandardContainer();
        void ImportedStringUtilityUsesSfFormattingAndBoolParsing();
        void FormatBorrowedTextWithStandardArguments();
        void FormatTimeSpanThroughImportedFormatter();
        void WideAdapterPreservesAllUtf16CodeUnits();
        void WideAdapterStreamsMixedBuffersAndHonorsStringSpecs();
        void FormatOnlySuppliedArguments();
        void FormatFullWidthIntegers();
        void ImportedEnumTracePreservesTextAndFieldValue();
        void TraceContextCorrelatesChildEvents();
        void TraceContextIncludesWideStringTerminator();
    };

    void Cases::SmokeTest()
    {
        unsigned char b = 137;
        std::wstring result = wformatString("{0:04x}", b);
        expect(result == L"0089") << fatal;
        result = wformatString("{0}", b);
        expect(result == L"137") << fatal;
        Foo f(123);
        result = wformatString("{0} {1}", f);
        expect(result == L"Foo: 123 >> 1 ** insert index too big <<") << fatal;
        expect(CopyCount == 0) << fatal;
    }

    void Cases::FormatEnumThroughImportedWriter()
    {
        std::string text;
        StringWriterA writer(text);
        writer.Write("{0}:{1}", LogLevel::Warning, 42);
        expect(text == "Warning :42") << fatal;
    }

    void Cases::FormatImportedStandardContainer()
    {
        std::vector<std::wstring> values{L"one", L"two"};
        expect(wformatString("{0}", values) == L"(one two)") << fatal;
    }

    void Cases::ImportedStringUtilityUsesSfFormattingAndBoolParsing()
    {
        expect(StringUtility::ToWString(Foo(17)) == L"Foo: 17") << fatal;
        expect(StringUtility::ToWString<int>(-42) == L"-42") << fatal;
        bool value = false;
        expect(StringUtility::TryFromWString(L"TrUe", value) && value) << fatal;
        expect(StringUtility::TryFromWString(L"false", value) && !value) << fatal;
    }

    void Cases::FormatBorrowedTextWithStandardArguments()
    {
        Foo value(17);
        int const copies = CopyCount;
        auto text = std::format("{:>9} {:04x} {}", opensf::as_text(value), 42,
            opensf::as_text(L"\u03a9\U0001f30d"));
        expect(text == "  Foo: 17 002a \u03a9\U0001f30d") << fatal;
        auto wide = std::format(L"{:>9} {:04x} {}", opensf::as_text(value), 42,
            opensf::as_text(L"\u03a9\U0001f30d"));
        expect(wide == L"  Foo: 17 002a \u03a9\U0001f30d") << fatal;
        expect(CopyCount == copies) << fatal;
    }

    void Cases::FormatTimeSpanThroughImportedFormatter()
    {
        auto timeout = TimeSpan::FromMilliseconds(1250);
        expect(std::format("timeout={:>8}", timeout) == "timeout=  01.250") << fatal;
        expect(std::format(L"timeout={}", timeout) == L"timeout=01.250") << fatal;
    }

    void Cases::WideAdapterPreservesAllUtf16CodeUnits()
    {
        std::wstring value = L"before";
        value.push_back(L'\0');
        value.append(L"after \U0001f30d");
        expect(std::format(L"[{}]", opensf::as_text(value)) == L"[" + value + L"]") << fatal;
    }

    void Cases::WideAdapterStreamsMixedBuffersAndHonorsStringSpecs()
    {
        struct Mixed
        {
            void WriteTo(TextWriter & writer, FormatOptions const &) const
            {
                writer.Write("n={0}", 42);
                writer.WriteChar(L'\u03a9');
                writer.WriteChar('!');
            }
        } value;

        std::array<wchar_t, 64> buffer;
        auto end = std::format_to(buffer.begin(), L"{0}|{0:}|{0:>6.4}|{0:?}", opensf::as_text(value));
        expect(std::wstring_view(buffer.begin(), end) == L"n=42\u03a9!|n=42\u03a9!|  n=42|\"n=42\u03a9!\"") << fatal;
    }

    void Cases::FormatOnlySuppliedArguments()
    {
        expect(formatString("{14}/{0}/{14}", 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14)
            == "14/0/14") << fatal;
        Foo value(17);
        int const copies = CopyCount;
        expect(wformatString(L"{1}: {0} {0}", value, L"item") == L"item: Foo: 17 Foo: 17") << fatal;
        expect(CopyCount == copies) << fatal;
        expect(formatString("{0} {2}", 1, 2) == "1 >> 2 ** insert index too big <<") << fatal;
    }

    void Cases::FormatFullWidthIntegers()
    {
        auto const min = std::numeric_limits<std::int64_t>::min();
        auto const max = std::numeric_limits<std::uint64_t>::max();
        expect(formatString("{0} {1}", min, max) == "-9223372036854775808 18446744073709551615") << fatal;
        expect(formatString("{0:B}", max) == "b'" + std::string(64, '1') + "'") << fatal;
        expect(formatString("{0:B}", min) == "b'-1" + std::string(63, '0') + "'") << fatal;
        expect(formatString("{0,08:X} {1:04x} {2:x}", 0xabcd, 0, -1) == "0000ABCD 0000 ffffffffffffffff") << fatal;
        expect(formatString("{0:05B} {1:4d} {1:04d}", 5, -7) == "b'00101'   -7 00-7") << fatal;
    }

    void Cases::ImportedEnumTracePreservesTextAndFieldValue()
    {
        auto activity = make_global<ActivityType::Trace>(ActivityType::ReplicaEvent);
        expect(wformatString(activity) == L"ReplicaEvent") << fatal;

        TraceEventContext context(1);
        context.Write(*activity);
        auto const & field = context.GetEvents()[0];
        unsigned int value;
        expect(field.Size == sizeof(value)) << fatal;
        std::memcpy(&value, reinterpret_cast<void const *>(field.Ptr), sizeof(value));
        expect(value == static_cast<unsigned int>(ActivityType::ReplicaEvent)) << fatal;
    }

    void Cases::TraceContextCorrelatesChildEvents()
    {
        struct Child
        {
            std::vector<std::uint16_t> & ids;
            void WriteToEtw(std::uint16_t id) const { ids.push_back(id); }
        };

        std::vector<std::uint16_t> ids;
        TraceEventContext context(2);
        context.Write(Child{ids});
        context.Write(std::vector<Child>{{ids}, {ids}});

        expect(ids.size() == 3) << fatal;
        auto fields = context.GetEvents();
        for (int i = 0; i < 2; ++i)
        {
            std::uint16_t id;
            expect(fields[i].Size == sizeof(id)) << fatal;
            std::memcpy(&id, reinterpret_cast<void const *>(fields[i].Ptr), sizeof(id));
            expect(id == ids[i]) << fatal;
            expect((id & 0xff) == i + 1) << fatal;
        }
        expect(ids[1] == ids[2]) << fatal;
    }

    void Cases::TraceContextIncludesWideStringTerminator()
    {
        TraceEventContext context(2);
        wchar_t const * missing = nullptr;
        wchar_t const * text = L"A\u03a9";
        wchar_t const * empty = L"";
        context.Write(missing);
        context.Write(text);
        context.Write(empty);

        auto fields = context.GetEvents();
        expect(reinterpret_cast<void const *>(fields[0].Ptr) == text) << fatal;
        expect(fields[0].Size == 6) << fatal;
        expect(fields[1].Size == 2) << fatal;
    }

    static const boost::ut::suite<"Common"> tests = []
    {
        using boost::ut::operator""_test;
        "Common/SmokeTest"_test = [] { Cases().SmokeTest(); };
        "Common/WriteBufferHonorsSpanBounds"_test = []
        {
            char const ascii[] = {'!', 'A', '\0', 'B', '!'};
            wchar_t const wide[] = {L'!', L'C', L'\0', L'D', L'!'};
            auto write = [&](TextWriter & writer) {
                writer.WriteBuffer(std::span<char const>{});
                writer.WriteBuffer(std::span(ascii).subspan(1, 3));
                writer.WriteBuffer(std::span<wchar_t const>{});
                writer.WriteBuffer(std::span(wide).subspan(1, 3));
                writer.WriteLine();
            };

            std::string narrow;
            StringWriterA narrowWriter(narrow);
            write(narrowWriter);
            expect(narrow == std::string("A\0BC\0D\r\n", 8));
            std::wstring text;
            StringWriter wideWriter(text);
            write(wideWriter);
            expect(text == std::wstring(L"A\0BC\0D\r\n", 8));
        };
        "Common/FormatEnumThroughImportedWriter"_test = [] { Cases().FormatEnumThroughImportedWriter(); };
        "Common/FormatImportedStandardContainer"_test = [] { Cases().FormatImportedStandardContainer(); };
        "Common/ImportedStringUtilityUsesSfFormattingAndBoolParsing"_test = [] { Cases().ImportedStringUtilityUsesSfFormattingAndBoolParsing(); };
        "Common/FormatBorrowedTextWithStandardArguments"_test = [] { Cases().FormatBorrowedTextWithStandardArguments(); };
        "Common/FormatTimeSpanThroughImportedFormatter"_test = [] { Cases().FormatTimeSpanThroughImportedFormatter(); };
        "Common/WideAdapterPreservesAllUtf16CodeUnits"_test = [] { Cases().WideAdapterPreservesAllUtf16CodeUnits(); };
        "Common/WideAdapterStreamsMixedBuffersAndHonorsStringSpecs"_test = [] { Cases().WideAdapterStreamsMixedBuffersAndHonorsStringSpecs(); };
        "Common/FormatOnlySuppliedArguments"_test = [] { Cases().FormatOnlySuppliedArguments(); };
        "Common/FormatFullWidthIntegers"_test = [] { Cases().FormatFullWidthIntegers(); };
        "Common/ImportedEnumTracePreservesTextAndFieldValue"_test = [] { Cases().ImportedEnumTracePreservesTextAndFieldValue(); };
        "Common/TraceContextCorrelatesChildEvents"_test = [] { Cases().TraceContextCorrelatesChildEvents(); };
        "Common/TraceContextIncludesWideStringTerminator"_test = [] { Cases().TraceContextIncludesWideStringTerminator(); };
    };
    }
//}
