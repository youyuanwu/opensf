#include "Common/CommonConfig.h"
#include "Common/Config.h"
#include "Common/DateTime.h"
#include "Common/FileWriter.h"
#include "Common/ErrorCode.h"
#include "Common/Guid.h"
#include "Common/NamingUri.h"
#include "Common/StopwatchTime.h"
#include "Common/TimeSpan.h"
#include "Common/TimerQueue.h"
#include "Common/TraceChannelType.h"
#include "Common/TraceKeywords.h"
#include "Common/TraceSinkFilter.h"
#include "Common/TraceSinkType.h"
#include "Common/TraceTaskCodes.h"
#include "Common/TraceTextFileSink.h"
#include "ServiceModel/federation/NodeId.h"

import std;
import boost.ut;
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
}

int main(int argc, char ** argv)
{
    using namespace boost::ut;
    using namespace Common;

    if (argc > 1)
    {
        if (argc != 2 || std::string_view(argv[1]) != "--perf") { return 1; }
        cfg<override> = {.filter = "PerfTest", .tag = {"perf"}};
    }

    "FileWriterUsesBytesForNarrowAndUtf16Spans"_test = []
    {
        auto path = Guid::NewGuid().ToString() + L".txt";
        FileWriter writer;
        expect(writer.TryOpen(path).IsSuccess()) << fatal;
        wchar_t const data[] = {L'\u03a9', L'\0', L'B', L'!'};
        writer.WriteBuffer({"A", 1});
        writer.WriteBuffer(std::span(data).first(3));
        writer.Close();

        File file;
        expect(file.TryOpen(path).IsSuccess()) << fatal;
        std::array<std::byte, 8> bytes{};
        auto read = file.TryRead(bytes.data(), static_cast<int>(bytes.size()));
        file.Close();
        File::Delete(path);
        expect(read == 7);
        expect(bytes[0] == std::byte{'A'} && std::memcmp(bytes.data() + 1, data, 6) == 0);
    };

    "DisabledTracesStillReadErrors"_test = []
    {
        TextTraceFixture fixture;
        ErrorCode error;
        error = ErrorCodeValue::Timeout;
        fixture.write("Legacy", "failed: {0}", error);
        error = ErrorCodeValue::Timeout;
        fixture.write.Fmt("Modern", "failed: {}", error);
        error = ErrorCodeValue::Timeout;
        fixture.write.FmtWide("Wide", L"failed: {}", error);
        error = ErrorCodeValue::Timeout;
        Trace.WriteTrace.Fmt(LogLevel::Silent, "Silent", "failed: {}", error);
        error = ErrorCodeValue::Success;
        expect(error.IsSuccess()) << fatal;
    };

    "NativeFormattersMatchSfText"_test = []
    {
        auto check = [](auto const & value)
        {
            auto expected = wformatString(value);
            expect(std::format(L"{}", value) == expected) << fatal;
            expect(std::format("{}", value) == StringUtility::Utf16ToUtf8(expected)) << fatal;
        };
        check(Guid::Empty());
        check(ErrorCode(ErrorCodeValue::Timeout));
        check(TimeSpan::FromMilliseconds(1250));
        check(DateTime::Zero);
        check(StopwatchTime::Zero);
        check(NamingUri(L"/service"));
        check(Federation::NodeId());
    };

    "VariadicTraceHelpersAcceptMoreThanNineArguments"_test = []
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
        expect(error.IsSuccess()) << fatal;
    };

    "FormatOnlyWhenEnabled"_test = []
    {
        TextTraceFixture fixture;
        struct Counted
        {
            mutable int calls = 0;
            void WriteTo(TextWriter & writer, FormatOptions const &) const
            {
                writer.Write("count={0}", ++calls);
            }
        } value;

        fixture.write("Legacy", "{0}", value);
        fixture.write.Fmt("Modern", "{}", opensf::as_text(value));
        fixture.write.FmtWide("Wide", L"{}", opensf::as_text(value));
        expect(eq(value.calls, 0)) << fatal;

        fixture.filter.SetDefaultLevel(LogLevel::Info);
        fixture.event.RefreshFilterStates(TraceSinkType::Console, fixture.filter);
        fixture.write("Legacy", L"id", "{14} {0,08:X}", 42, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, value);
        expect(eq(value.calls, 1)) << fatal;
        fixture.write.Fmt("Modern", L"id", "{} {:08X}", opensf::as_text(value), 42);
        expect(eq(value.calls, 2)) << fatal;
        fixture.write.FmtWideWithId("Wide", L"id", L"{} {:08X}", opensf::as_text(value), 42);
        expect(eq(value.calls, 3)) << fatal;
    };

    tag("perf") / "PerfTest"_test = []
    {
        TextTraceFixture fixture;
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
            std::clog << name << ": " << std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count()
                / iterations << " ns/call" << '\n';
            return length;
        };

        measure("Disabled legacy", [&](int i) { fixture.write("Test", "node={0,08:X}", i); return 0; });
        measure("Disabled Fmt", [&](int i) { fixture.write.Fmt("Test", "node={:08X}", i); return 0; });
        auto legacy = measure("Legacy UTF-16", [](int i) { return wformatString("node={0,08:X}", i).size(); });
        auto modern = measure("Standard to UTF-16", [](int i)
        {
            return StringUtility::Utf8ToUtf16(std::format("node={:08X}", i)).size();
        });
        expect(eq(legacy, modern)) << fatal;

        auto const timeout = TimeSpan::FromMilliseconds(1250);
        auto viaUtf8 = measure("SF adapter via UTF-8", [&](int i)
        {
            return StringUtility::Utf8ToUtf16(std::format("node={} timeout={}", i, timeout)).size();
        });
        auto direct = measure("SF adapter direct UTF-16", [&](int i)
        {
            return std::format(L"node={} timeout={}", i, timeout).size();
        });
        expect(eq(viaUtf8, direct)) << fatal;
    };

    "GrowingTraceBufferPreservesEarlierFields"_test = []
    {
        TraceEventContext context(3);
        std::string const borrowed = "borrowed";
        std::string const first(TraceEventContext::BufferSize, 'a');
        std::wstring wide(TraceEventContext::MaxUnicodeStringSize + 1, L'\u03a9');
        context.Write(borrowed);
        context.WriteCopy(first);
        context.WriteCopy(wide);

        auto fields = context.GetEvents();
        expect(reinterpret_cast<void const *>(fields[0].Ptr) == borrowed.c_str()) << fatal;
        expect(eq(fields[1].Size, first.size() + 1)) << fatal;
        expect(std::memcmp(reinterpret_cast<void const *>(fields[1].Ptr), first.c_str(), fields[1].Size) == 0) << fatal;
        wide.resize(TraceEventContext::MaxUnicodeStringSize);
        expect(eq(fields[2].Size, (wide.size() + 1) * sizeof(wchar_t))) << fatal;
        expect(std::memcmp(reinterpret_cast<void const *>(fields[2].Ptr), wide.c_str(), fields[2].Size) == 0) << fatal;
    };

    "CopiedStringsAreBoundedAndNullTerminated"_test = []
    {
        TraceEventContext context(3);
        context.WriteCopy(std::string());
        context.WriteCopy(std::wstring());
        context.WriteCopy(std::string(TraceEventContext::MaxStringSize + 1, 'x'));

        auto fields = context.GetEvents();
        expect(eq(fields[0].Size, 1u)) << fatal;
        expect(eq(fields[1].Size, 2u)) << fatal;
        expect(std::memcmp(reinterpret_cast<void const *>(fields[0].Ptr), "", 1) == 0) << fatal;
        expect(std::memcmp(reinterpret_cast<void const *>(fields[1].Ptr), L"", 2) == 0) << fatal;
        std::string const expected(TraceEventContext::MaxStringSize, 'x');
        expect(eq(fields[2].Size, expected.size() + 1)) << fatal;
        expect(std::memcmp(reinterpret_cast<void const *>(fields[2].Ptr), expected.c_str(), fields[2].Size) == 0) << fatal;
    };

    "SerializedTimerTraceExcludesQueueTime"_test = []
    {
        Config config;
        auto & settings = CommonConfig::GetConfig();
        auto threshold = settings.TimerQueueDispatchTimeThreshold;
        settings.TimerQueueDispatchTimeThreshold = TimeSpan::FromMilliseconds(20);
        TimerQueue queue(false);
        settings.TimerQueueDispatchTimeThreshold = threshold;

        auto path = Guid::NewGuid().ToString() + L".trace";
        TraceTextFileSink::SetOption(L"");
        TraceTextFileSink::SetPath(path);

        // The fast callback queues behind the slow one. A third callback drains both traces.
        auto drained = std::make_shared<std::promise<void>>();
        queue.Enqueue("SlowTimer", [] { std::this_thread::sleep_for(std::chrono::milliseconds(60)); }, TimeSpan::Zero);
        queue.Enqueue("FastTimer", [] {}, TimeSpan::FromMilliseconds(5));
        queue.Enqueue("Drain", [drained] { drained->set_value(); }, TimeSpan::FromMilliseconds(10));
        auto status = drained->get_future().wait_for(std::chrono::seconds(5));
        TraceProvider::Test_ReloadConfiguration(config);

        std::ifstream file(StringUtility::Utf16ToUtf8(path));
        std::string output(std::istreambuf_iterator<char>{file}, {});
        file.close();
        File::Delete(path);
        expect(status == std::future_status::ready) << fatal;
        expect(output.contains("'SlowTimer': slow callback"));
        expect(!output.contains("'FastTimer': slow callback"));
    };
}
