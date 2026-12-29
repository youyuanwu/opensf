#include "Common/Atomics.h"
#include "Common/BigInteger.h"
#include "Common/ByteBuffer.h"
#include "Common/DateTime.h"
#include "Common/FabricConstants.h"
#include "Common/Stopwatch.h"

import std;
import boost.ut;

namespace
{
    using namespace Common;
    using boost::ut::expect;

    boost::ut::suite<"NativeValues"> const tests = []
    {
        using boost::ut::operator""_test;

        "NativeValues/ByteBufferPreservesUtf16CodeUnits"_test = []
        {
            auto bytes = StringToByteBuffer(std::wstring(L"A\0\u20ac", 3));
            expect(bytes == ByteBuffer{0x41, 0, 0, 0, 0xac, 0x20});
        };

        "NativeValues/UnixEpochRetainsTickPrecision"_test = []
        {
            auto before = DateTime::FromUnixTime(-1, 999999900);
            auto epoch = DateTime::FromUnixTime(0, 0);
            expect((epoch - before).Ticks == 1);
            expect(before.ToIsoString() == L"1969-12-31T23:59:59.999Z");
            expect(epoch.ToIsoString() == L"1970-01-01T00:00:00.000Z");
        };

        "NativeValues/CounterFrequencyConvertsToSeconds"_test = []
        {
            auto second = Stopwatch::ConvertTimestampToTicks(Stopwatch::Frequency);
            expect(std::abs(second - TimeSpan::TicksPerSecond) < 1.0);
        };
    };
}
