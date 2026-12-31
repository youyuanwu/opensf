#include "Common/TraceDescriptors.h"
#include "Common/TraceEvent.h"
#include "Common/TraceSinkFilter.h"

import std;
import boost.ut;
import opensf.fabriccommon.internal;

namespace
{
    struct Record
    {
        Common::TraceEventDescriptor event;
        std::vector<std::byte> bytes;
    };

    thread_local std::vector<Record> records;
}

extern "C" void __wrap_TraceWrapperBinaryStructured(
    unsigned char *, unsigned short id, unsigned char version, unsigned char channel,
    unsigned char level, unsigned char opcode, unsigned short task, unsigned long long keyword,
    unsigned char * data, unsigned long size)
{
    auto bytes = std::as_bytes(std::span(data, size));
    records.push_back({{id, version, channel, level, opcode, task, keyword}, {bytes.begin(), bytes.end()}});
}

int main()
{
    using namespace boost::ut;
    using namespace Common;

    "ManagedTracePreservesMetadataAndFull64KiBPayload"_test = []
    {
        // GenericEventDescriptor.cs uses explicit field offsets, not the C++ declaration.
        constexpr std::array<std::byte, 16> managed{
            std::byte{17}, std::byte{}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}, std::byte{6}, std::byte{},
            std::byte{1}, std::byte{}, std::byte{}, std::byte{}, std::byte{1}, std::byte{}, std::byte{}, std::byte{0x80}};
        auto event = std::bit_cast<TraceEventDescriptor>(managed);
        constexpr std::uint32_t maxPayload = 64 * 1024;
        std::vector<std::byte> bytes(maxPayload, std::byte{0x5a});
        bytes.front() = std::byte{};
        bytes.back() = std::byte{0xff};
        TraceDataDescriptor fields[] = {
            {reinterpret_cast<std::uintptr_t>(bytes.data()), 1, 0},
            {},
            {reinterpret_cast<std::uintptr_t>(bytes.data() + 1), maxPayload - 1, 0}};
        FABRIC_ETW_TRACE_EVENT_PAYLOAD payload{&event, {3, fields}, nullptr};
        records.clear();
        expect(WriteManagedStructuredTrace(&payload) == Common::HResultValues::Success) << fatal;
        expect(records.size() == 1u) << fatal;
        auto const & actual = records.front().event;
        expect(actual.Id == 17 && actual.Version == 2 && actual.Channel == 3);
        expect(actual.Level == 4 && actual.Opcode == 5 && actual.Task == 6);
        expect(actual.Keyword == 0x8000000100000001ULL && std::ranges::equal(records.front().bytes, bytes));

        ++fields[2].Size;
        expect(WriteManagedStructuredTrace(&payload) == Common::HResultValues::Success);
        expect(records.size() == 1u);
    };

    "ManagedTraceDistinguishesEmptyAndMissingDescriptors"_test = []
    {
        TraceEventDescriptor event{};
        FABRIC_ETW_TRACE_EVENT_PAYLOAD payload{};
        expect(WriteManagedStructuredTrace(nullptr) == Common::HResultValues::ArgumentNull);
        expect(WriteManagedStructuredTrace(&payload) == Common::HResultValues::ArgumentNull);
        payload.EventDescriptor = &event;
        records.clear();
        expect(WriteManagedStructuredTrace(&payload) == Common::HResultValues::Success);
        expect(records.size() == 1u && records.front().bytes.empty());
        payload.EventDataDescriptorList.Count = 1;
        expect(WriteManagedStructuredTrace(&payload) == Common::HResultValues::ArgumentNull);
    };

    "NativeQueryTraceSplitsKeywordsWithoutChangingThePayload"_test = []
    {
        TraceSinkFilter filter;
        TraceEvent event{TraceTaskCodes::General, "General", 4, "Query", LogLevel::Info,
            TraceChannelType::Debug, TRACE_KEYWORDS2(Default, ForQuery), "{0}", 0, filter};
        event.AddField<std::string>("value");
        std::byte text[]{std::byte{'a'}, std::byte{}};
        TraceDataDescriptor field{reinterpret_cast<std::uintptr_t>(text), sizeof(text), 0};
        records.clear();
        event.Write(&field);
        expect(records.size() == 2u) << fatal;
        auto mask = TraceKeywords::Default | TraceKeywords::ForQuery;
        expect((records[0].event.Keyword & mask) == TraceKeywords::Default);
        expect((records[1].event.Keyword & mask) == TraceKeywords::ForQuery);
        expect(std::ranges::equal(records[0].bytes, text));
        expect(std::ranges::equal(records[1].bytes, records[0].bytes));
    };
}
