#include <FabricCommon_.h>
#include "Common/TraceEvent.h"
#include "Common/TraceSinkFilter.h"

import std;
import boost.ut;

namespace
{
    struct Record
    {
        EVENT_DESCRIPTOR event;
        std::vector<unsigned char> bytes;
    };

    thread_local std::vector<Record> records;
}

extern "C" void __wrap_TraceWrapperBinaryStructured(
    unsigned char *, unsigned short id, unsigned char version, unsigned char channel,
    unsigned char level, unsigned char opcode, unsigned short task, unsigned long long keyword,
    unsigned char * data, unsigned long size)
{
    records.push_back({{id, version, channel, level, opcode, task, keyword}, {data, data + size}});
}

int main()
{
    using namespace boost::ut;
    using namespace Common;

    "ManagedTracePreservesMetadataAndFull64KiBPayload"_test = []
    {
        EVENT_DESCRIPTOR event{17, 2, 3, 4, 5, 6, 0x100000001ULL};
        std::vector<unsigned char> bytes(MAX_LTTNG_EVENT_DATA_SIZE, 0x5a);
        bytes.front() = 0;
        bytes.back() = 0xff;
        EVENT_DATA_DESCRIPTOR fields[] = {
            {reinterpret_cast<ULONGLONG>(bytes.data()), 1, 0},
            {},
            {reinterpret_cast<ULONGLONG>(bytes.data() + 1), MAX_LTTNG_EVENT_DATA_SIZE - 1, 0}};
        FABRIC_ETW_TRACE_EVENT_PAYLOAD payload{&event, {3, fields}, nullptr};
        records.clear();
        expect(WriteManagedStructuredTrace(&payload) == S_OK) << fatal;
        expect(records.size() == 1u) << fatal;
        auto const & actual = records.front().event;
        expect(actual.Id == event.Id && actual.Version == event.Version && actual.Channel == event.Channel);
        expect(actual.Level == event.Level && actual.Opcode == event.Opcode && actual.Task == event.Task);
        expect(actual.Keyword == event.Keyword && records.front().bytes == bytes);

        ++fields[2].Size;
        expect(WriteManagedStructuredTrace(&payload) == S_OK);
        expect(records.size() == 1u);
    };

    "ManagedTraceDistinguishesEmptyAndMissingDescriptors"_test = []
    {
        EVENT_DESCRIPTOR event{};
        FABRIC_ETW_TRACE_EVENT_PAYLOAD payload{};
        expect(WriteManagedStructuredTrace(nullptr) == E_POINTER);
        expect(WriteManagedStructuredTrace(&payload) == E_POINTER);
        payload.EventDescriptor = &event;
        records.clear();
        expect(WriteManagedStructuredTrace(&payload) == S_OK);
        expect(records.size() == 1u && records.front().bytes.empty());
        payload.EventDataDescriptorList.Count = 1;
        expect(WriteManagedStructuredTrace(&payload) == E_POINTER);
    };

    "NativeQueryTraceSplitsKeywordsWithoutChangingThePayload"_test = []
    {
        TraceSinkFilter filter;
        TraceEvent event{TraceTaskCodes::General, "General", 4, "Query", LogLevel::Info,
            TraceChannelType::Debug, TRACE_KEYWORDS2(Default, ForQuery), "{0}", 0, filter};
        event.AddField<std::string>("value");
        unsigned char text[]{'a', 0};
        EVENT_DATA_DESCRIPTOR field{reinterpret_cast<ULONGLONG>(text), sizeof(text), 0};
        records.clear();
        event.Write(&field);
        expect(records.size() == 2u) << fatal;
        auto mask = TraceKeywords::Default | TraceKeywords::ForQuery;
        expect((records[0].event.Keyword & mask) == TraceKeywords::Default);
        expect((records[1].event.Keyword & mask) == TraceKeywords::ForQuery);
        expect(records[0].bytes == std::vector<unsigned char>{'a', 0});
        expect(records[1].bytes == records[0].bytes);
    };
}
