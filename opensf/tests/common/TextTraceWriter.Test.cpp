#include "Common/DateTime.h"
#include "Common/ErrorCode.h"
#include "Common/Guid.h"
#include "Common/NamingUri.h"
#include "Common/StopwatchTime.h"
#include "Common/TimeSpan.h"
#include "Common/TraceChannelType.h"
#include "Common/TraceKeywords.h"
#include "Common/TraceSinkFilter.h"
#include "Common/TraceSinkType.h"
#include "Common/TraceTaskCodes.h"
#include "ServiceModel/federation/NodeId.h"
#include <boost/test/unit_test.hpp>

import std;
import opensf.common.strings;
import opensf.common.tracing;

namespace Common
{
    struct TextTraceFixture
    {
        TraceSinkFilter filter;
        TraceEvent event{TraceTaskCodes::General, "General", 0, "Text", LogLevel::Info,
            TraceChannelType::Debug, TraceKeywords::Default, "{2}", 0, filter};
        TextTraceWriter const write{event};

        TextTraceFixture()
        {
            filter.SetDefaultLevel(LogLevel::Silent);
            event.RefreshFilterStates(TraceSinkType::ETW, filter);
            event.RefreshFilterStates(TraceSinkType::TextFile, filter);
            event.RefreshFilterStates(TraceSinkType::Console, filter);
        }
    };

    BOOST_FIXTURE_TEST_SUITE(TextTraceWriterTests, TextTraceFixture)

    BOOST_AUTO_TEST_CASE(DisabledTracesStillReadErrors)
    {
        ErrorCode error;
        error = ErrorCodeValue::Timeout;
        write("Legacy", "failed: {0}", error);
        error = ErrorCodeValue::Timeout;
        write.Fmt("Modern", "failed: {}", error);
        error = ErrorCodeValue::Timeout;
        write.FmtWide("Wide", L"failed: {}", error);
        error = ErrorCodeValue::Timeout;
        Trace.WriteTrace.Fmt(LogLevel::Silent, "Silent", "failed: {}", error);
        error = ErrorCodeValue::Success;
        BOOST_REQUIRE(error.IsSuccess());
    }

    BOOST_AUTO_TEST_CASE(NativeFormattersMatchSfText)
    {
        auto check = [](auto const & value)
        {
            auto expected = wformatString(value);
            BOOST_REQUIRE(std::format(L"{}", value) == expected);
            BOOST_REQUIRE(std::format("{}", value) == StringUtility::Utf16ToUtf8(expected));
        };
        check(Guid::Empty());
        check(ErrorCode(ErrorCodeValue::Timeout));
        check(TimeSpan::FromMilliseconds(1250));
        check(DateTime::Zero);
        check(StopwatchTime::Zero);
        check(NamingUri(L"/service"));
        check(Federation::NodeId());
    }

    BOOST_AUTO_TEST_CASE(VariadicTraceHelpersAcceptMoreThanNineArguments)
    {
        ErrorCode error;
        error = ErrorCodeValue::Timeout;
        TraceNoise(TraceTaskCodes::General, "Global", L"id", "{9}", 0, 1, 2, 3, 4, 5, 6, 7, 8, error);
        error = ErrorCodeValue::Timeout;
        Trace.WriteTrace(LogLevel::Noise, "Level", "{9}", 0, 1, 2, 3, 4, 5, 6, 7, 8, error);
        error = ErrorCodeValue::Timeout;
        Trace.WriteTrace.Fmt(LogLevel::Noise, "Level", L"id", "failed: {}", error);
        error = ErrorCodeValue::Timeout;
        Trace.WriteTrace.FmtWideWithId(LogLevel::Noise, "Level", L"id", L"failed: {}", error);
        error = ErrorCodeValue::Success;
        BOOST_REQUIRE(error.IsSuccess());
    }

    BOOST_AUTO_TEST_CASE(FormatOnlyWhenEnabled)
    {
        struct Counted
        {
            mutable int calls = 0;
            void WriteTo(TextWriter & writer, FormatOptions const &) const
            {
                writer.Write("count={0}", ++calls);
            }
        } value;

        write("Legacy", "{0}", value);
        write.Fmt("Modern", "{}", opensf::as_text(value));
        write.FmtWide("Wide", L"{}", opensf::as_text(value));
        BOOST_REQUIRE_EQUAL(value.calls, 0);

        filter.SetDefaultLevel(LogLevel::Info);
        event.RefreshFilterStates(TraceSinkType::Console, filter);
        write("Legacy", L"id", "{14} {0,08:X}", 42, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, value);
        BOOST_REQUIRE_EQUAL(value.calls, 1);
        write.Fmt("Modern", L"id", "{} {:08X}", opensf::as_text(value), 42);
        BOOST_REQUIRE_EQUAL(value.calls, 2);
        write.FmtWideWithId("Wide", L"id", L"{} {:08X}", opensf::as_text(value), 42);
        BOOST_REQUIRE_EQUAL(value.calls, 3);
    }

    BOOST_AUTO_TEST_CASE(PerfTest)
    {
        auto measure = [](char const * name, auto operation)
        {
            constexpr int iterations = 100000;
            auto start = std::chrono::steady_clock::now();
            size_t length = 0;
            for (int i = 0; i < iterations; ++i)
            {
                length += operation(i);
            }
            auto elapsed = std::chrono::steady_clock::now() - start;
            BOOST_TEST_MESSAGE(name << ": " << std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count()
                / iterations << " ns/call");
            return length;
        };

        measure("Disabled legacy", [&](int i) { write("Test", "node={0,08:X}", i); return 0; });
        measure("Disabled Fmt", [&](int i) { write.Fmt("Test", "node={:08X}", i); return 0; });
        auto legacy = measure("Legacy UTF-16", [](int i) { return wformatString("node={0,08:X}", i).size(); });
        auto modern = measure("Standard to UTF-16", [](int i)
        {
            return StringUtility::Utf8ToUtf16(std::format("node={:08X}", i)).size();
        });
        BOOST_REQUIRE_EQUAL(legacy, modern);

        auto const timeout = TimeSpan::FromMilliseconds(1250);
        auto viaUtf8 = measure("SF adapter via UTF-8", [&](int i)
        {
            return StringUtility::Utf8ToUtf16(std::format("node={} timeout={}", i, timeout)).size();
        });
        auto direct = measure("SF adapter direct UTF-16", [&](int i)
        {
            return std::format(L"node={} timeout={}", i, timeout).size();
        });
        BOOST_REQUIRE_EQUAL(viaUtf8, direct);
    }

    BOOST_AUTO_TEST_SUITE_END()

    BOOST_AUTO_TEST_SUITE(TraceEventContextTests)

    BOOST_AUTO_TEST_CASE(GrowingTraceBufferPreservesEarlierFields)
    {
        TraceEventContext context(3);
        std::string const borrowed = "borrowed";
        std::string const first(TraceEventContext::BufferSize, 'a');
        std::wstring wide(TraceEventContext::MaxUnicodeStringSize + 1, L'\u03a9');
        context.Write(borrowed);
        context.WriteCopy(first);
        context.WriteCopy(wide);

        auto fields = context.GetEvents();
        BOOST_REQUIRE(reinterpret_cast<void const *>(fields[0].Ptr) == borrowed.c_str());
        BOOST_REQUIRE_EQUAL(fields[1].Size, first.size() + 1);
        BOOST_REQUIRE(std::memcmp(reinterpret_cast<void const *>(fields[1].Ptr), first.c_str(), fields[1].Size) == 0);
        wide.resize(TraceEventContext::MaxUnicodeStringSize);
        BOOST_REQUIRE_EQUAL(fields[2].Size, (wide.size() + 1) * sizeof(wchar_t));
        BOOST_REQUIRE(std::memcmp(reinterpret_cast<void const *>(fields[2].Ptr), wide.c_str(), fields[2].Size) == 0);
    }

    BOOST_AUTO_TEST_CASE(CopiedStringsAreBoundedAndNullTerminated)
    {
        TraceEventContext context(3);
        context.WriteCopy(std::string());
        context.WriteCopy(std::wstring());
        context.WriteCopy(std::string(TraceEventContext::MaxStringSize + 1, 'x'));

        auto fields = context.GetEvents();
        BOOST_REQUIRE_EQUAL(fields[0].Size, 1u);
        BOOST_REQUIRE_EQUAL(fields[1].Size, 2u);
        BOOST_REQUIRE(std::memcmp(reinterpret_cast<void const *>(fields[0].Ptr), "", 1) == 0);
        BOOST_REQUIRE(std::memcmp(reinterpret_cast<void const *>(fields[1].Ptr), L"", 2) == 0);
        std::string const expected(TraceEventContext::MaxStringSize, 'x');
        BOOST_REQUIRE_EQUAL(fields[2].Size, expected.size() + 1);
        BOOST_REQUIRE(std::memcmp(reinterpret_cast<void const *>(fields[2].Ptr), expected.c_str(), fields[2].Size) == 0);
    }

    BOOST_AUTO_TEST_SUITE_END()
}
