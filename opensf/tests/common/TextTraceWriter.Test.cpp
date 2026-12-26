#include "Common/TextTraceWriter.h"
#include "Common/ErrorCode.h"
#include "Common/FormatHandler.h"
#include "Common/StdFormat.h"
#include "Common/StringUtility.h"
#include "Common/TimeSpan.h"
#include "Common/TraceSinkFilter.h"
#include <boost/test/unit_test.hpp>
#include <chrono>
#include <format>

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

    BOOST_AUTO_TEST_CASE(DisabledLegacyTraceStillReadsError)
    {
        ErrorCode error;
        error = ErrorCodeValue::Timeout;
        write("Legacy", "failed: {0}", error);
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
            return StringUtility::Utf8ToUtf16(std::format("node={} timeout={}", i, opensf::as_text(timeout))).size();
        });
        auto direct = measure("SF adapter direct UTF-16", [&](int i)
        {
            return std::format(L"node={} timeout={}", i, opensf::as_text(timeout)).size();
        });
        BOOST_REQUIRE_EQUAL(viaUtf8, direct);
    }

    BOOST_AUTO_TEST_SUITE_END()
}
