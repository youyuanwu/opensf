#include "Common/DateTime.h"
#include "Common/DateTimeInterop.h"
#include "Common/Stopwatch.h"
#include "Common/StringUtility.h"
#include "Common/SizeEstimatorHelper.h"
#include "Common/VariableArgument.h"
#include "Common/Guid.h"
#include "Common/LargeInteger.h"
#include "Common/ServiceInfoUtility.h"
#include "ServiceModel/NodeIdInterop.h"

#if defined(__IID_DEFINED__) || defined(__IUnknown_INTERFACE_DEFINED__) || defined(FAILED)
#error Common value headers must not include PAL
#endif

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.fabrictypes;
import opensf.win32types;

namespace
{
    using namespace Common;
    using boost::ut::expect;

    boost::ut::suite<"FormattingTypes"> const tests = []
    {
        using boost::ut::operator""_test;

        "FormattingTypes/Utf16ArrayPreservesNullEntriesAndLengths"_test = []
        {
            wchar_t const * items[]{L"A\xd83d\xde80", nullptr, L""};
            std::vector<std::wstring> values;
            expect(StringUtility::FromLPCWSTRArray(3, items, values) == HResultValues::Success);
            expect(values == std::vector<std::wstring>{items[0], L"", L""});
            expect(StringUtility::GetDataLength(items[0]) == 8u);
            expect(StringUtility::GetDataLength(items[1]) == 0u);
            expect(StringUtility::GetDataLength(items[2]) == 2u);
        };

        "FormattingTypes/NativeIntegersPreserveSignAndWidth"_test = []
        {
            expect(wformatString("{0} {1} {2}", std::int8_t{-128}, -2147483647L, 4294967295UL)
                == L"-128 -2147483647 4294967295");
            expect(wformatString("{0} {1:x}", std::numeric_limits<long long>::min(),
                std::numeric_limits<unsigned long long>::max()) == L"-9223372036854775808 ffffffffffffffff");
            expect(wformatString("{0} {1} {2}", true, 'a', L'b') == L"true a b");
        };

        "FormattingTypes/CompressedSizeUsesTheWholeValue"_test = []
        {
            expect(SizeEstimatorHelper::EstimateDynamicSerializationSize(std::uint64_t{1} << 32) == 8u);
            expect(SizeEstimatorHelper::EstimateDynamicSerializationSize(std::int64_t{-4294967296}) == 8u);
            expect(SizeEstimatorHelper::EstimateDynamicSerializationSize(0.5) == 8u);
            expect(SizeEstimatorHelper::EstimateDynamicSerializationSize(std::uint64_t{0}) == 0u);
        };

        "FormattingTypes/ByteVectorUsesRawPayloadSize"_test = []
        {
            std::vector<std::byte> bytes{std::byte{0}, std::byte{0x80}, std::byte{0xff}};
            expect(SizeEstimatorHelper::EvaluateDynamicSize(bytes) == bytes.size());
            expect(wformatString("{0} {1:x}", bytes[1], bytes[2]) == L"128 ff");
            expect(SizeEstimatorHelper::EvaluateDynamicSize(std::vector<std::byte>{}) == 0u);
        };

        "FormattingTypes/FileTimeRetainsSubMillisecondTicks"_test = []
        {
            auto value = DateTime::FromUnixTime(0, 123456789);
            expect(value.Ticks == 116444736001234567LL);
            expect(DateTimeInterop::FromLargeInteger(DateTimeInterop::ToLargeInteger(value)) == value);
            expect(DateTimeInterop::FromFileTime(DateTimeInterop::ToFileTime(value)) == value);
            expect(DateTimeInterop::ToSystemTime(value).wMilliseconds == 123);
            FILETIME allBits{0xffffffffu, 0xffffffffu};
            expect(DateTimeInterop::FromFileTime(allBits).Ticks == -1);
            auto split = DateTimeInterop::ToFileTime(DateTime(std::numeric_limits<std::int64_t>::min()));
            expect(split.dwHighDateTime == 0x80000000u && split.dwLowDateTime == 0u);
        };

        "FormattingTypes/NodeIdRetainsBothWords"_test = []
        {
            FABRIC_NODE_ID id{0x8000000000000001ULL, 0xfedcba9876543210ULL, nullptr};
            auto value = ServiceModel::NodeIdInterop::FromPublicApi(id);
            expect(value.Low == id.Low && value.High == id.High);
            auto result = ServiceModel::NodeIdInterop::ToPublicApi(value);
            expect(result.Low == id.Low && result.High == id.High && result.Reserved == nullptr);
        };

        "FormattingTypes/XmlAndSdkOverloads"_test = []
        {
            FABRIC_EPOCH epoch{42, 16, nullptr};
            expect(wformatString("{0} {1} {2} {3}", XmlNodeType_EndElement,
                FABRIC_HEALTH_STATE_WARNING, epoch, std::numeric_limits<std::uint32_t>::max())
                == L"XmlNodeType_EndElement Warning 42.10 4294967295");
        };

        "FormattingTypes/PartitionIdPreservesGuidBytes"_test = []
        {
            FABRIC_PARTITION_ID id{0xabcdef01, 0x1234, 0x5678, {0x90, 0xab, 0xcd, 0xef, 1, 2, 3, 4}};
            FABRIC_NAMED_PARTITION_INFORMATION named{id, L"partition", nullptr};
            FABRIC_SERVICE_PARTITION_INFORMATION partition{FABRIC_SERVICE_PARTITION_KIND_NAMED, &named};
            Guid guid(ServiceInfoUtility::GetPartitionId(&partition));
            std::vector<std::byte> bytes;
            guid.ToBytes(bytes);
            expect(Guid(bytes) == guid);
            expect(wformatString("{0}", guid) == L"abcdef01-1234-5678-90ab-cdef01020304");
        };
    };
}
