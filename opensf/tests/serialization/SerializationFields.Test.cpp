#include "Common/ActivityDescription.h"
#include <cstdint>
#include "Common/EnvironmentMap.h"
#include "Common/ErrorCode.h"
#include "Common/FabricSerializer.h"
#include "Common/FabricVersionInstance.h"
#include "Common/SizeEstimatorHelper.h"
#include "Common/Uri.h"
#include "Common/VersionRangeCollection.h"
#include "ServiceModel/ServicePackageVersionInstance.h"
#include "ServiceModel/federation/NodeInstance.h"

#if defined(NT_ERROR) || defined(K_STATUS_SCOPE_END) || defined(STATUS_INSUFFICIENT_RESOURCES)
#error Serialization importers must not need NT or KTL status macros
#endif

import std;
import boost.ut;

DEFINE_USER_MAP_UTILITY(std::uint64_t, std::wstring)

std::vector<std::byte> RoundTripHeaderWords(std::vector<std::byte> & bytes);
std::vector<std::byte> RoundTripHeaderMap(std::vector<std::byte> & bytes);
std::vector<std::byte> RoundTripHeaderIdMap(std::vector<std::byte> & bytes);

namespace
{
    using boost::ut::expect;
    using boost::ut::fatal;

    struct IntegerRecord : Serialization::FabricSerializable
    {
        Common::LargeInteger value;
        FABRIC_FIELDS_01(value);
    };

    struct IntegerWords : Serialization::FabricSerializable
    {
        std::uint64_t high;
        std::uint64_t low;
        FABRIC_FIELDS_02(high, low);
    };

    struct SingleWord : Serialization::FabricSerializable
    {
        std::uint64_t high;
        FABRIC_FIELDS_01(high);
    };

    struct ByteRecord : Serialization::FabricSerializable
    {
        Common::ByteBuffer payload;
        FABRIC_FIELDS_01(payload);
    };

    struct StringMapRecord : Serialization::FabricSerializable
    {
        std::map<std::wstring, std::wstring> entries;
        FABRIC_FIELDS_01(entries);
    };

    struct IdMapRecord : Serialization::FabricSerializable
    {
        std::map<std::uint64_t, std::wstring> entries;
        FABRIC_FIELDS_01(entries);
    };

    std::vector<std::byte> Serialize(Serialization::FabricSerializable const & value)
    {
        std::vector<std::byte> bytes;
        expect(Common::FabricSerializer::Serialize(&value, bytes).IsSuccess()) << fatal;
        return bytes;
    }

    template <typename T>
    T RoundTrip(T const & value)
    {
        auto bytes = Serialize(value);
        T restored;
        expect(Common::FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
        return restored;
    }
}

int main()
{
    using namespace boost::ut;

    "ByteBufferPreservesUCharArrayEncoding"_test = []
    {
        ByteRecord record;
        // Scope begin, empty UChar array, scope end, object end.
        constexpr std::uint8_t empty[]{0x1f, 0xc4, 0x2f, 0x3f};
        expect(std::ranges::ends_with(Serialize(record), std::as_bytes(std::span(empty))));
        expect(RoundTrip(record).payload.empty());

        record.payload = {std::byte{}, std::byte{0x80}, std::byte{0xff}};
        constexpr std::uint8_t populated[]{0x1f, 0x84, 3, 0, 0x80, 0xff, 0x2f, 0x3f};
        expect(std::ranges::ends_with(Serialize(record), std::as_bytes(std::span(populated))));
        expect(std::ranges::equal(RoundTrip(record).payload, record.payload));
    };

    "ImportedStringMapPreservesHeaderEncoding"_test = []
    {
        StringMapRecord record;
        record.entries = {{L"network", L"\u03a9"}, {L"package", L""}};
        auto bytes = Serialize(record);
        expect(std::ranges::equal(RoundTripHeaderMap(bytes), bytes));
    };

    "ImportedUserMapPreservesHeaderEncoding"_test = []
    {
        IdMapRecord record;
        record.entries = {{0, L""}, {0x100000001ULL, L"replica"}};
        auto bytes = Serialize(record);
        expect(std::ranges::equal(RoundTripHeaderIdMap(bytes), bytes));
    };

    "MissingTrailingFieldPreservesDefault"_test = []
    {
        SingleWord original;
        original.high = 42;
        auto bytes = Serialize(original);
        IntegerWords expected;
        expected.high = original.high;
        expected.low = 123;
        expect(std::ranges::equal(RoundTripHeaderWords(bytes), Serialize(expected)));
    };

    "LargeIntegerPreservesHighThenLowEncoding"_test = []
    {
        IntegerWords words;
        words.high = 0x1122334455667788ULL;
        words.low = 0x8877665544332211ULL;
        auto bytes = Serialize(words);
        expect(std::ranges::equal(RoundTripHeaderWords(bytes), bytes));

        IntegerRecord record;
        expect(Common::FabricSerializer::Deserialize(record, bytes).IsSuccess()) << fatal;
        expect(record.value == Common::LargeInteger(words.high, words.low));
        expect(std::ranges::equal(Serialize(record), bytes));
        expect(eq(Common::SizeEstimatorHelper::EvaluateDynamicSize(record.value), 2 * sizeof(std::uint64_t)));
        expect(eq(Common::SizeEstimatorHelper::EvaluateDynamicSize(Common::LargeInteger(0, 1)), sizeof(std::uint64_t)));
    };

    "CommonValueFieldsRoundTrip"_test = []
    {
        Common::Uri uri(L"fabric", L"", L"/app/service");
        expect(RoundTrip(uri) == uri);

        Common::FabricVersionInstance version(
            Common::FabricVersion(Common::FabricCodeVersion(1, 2, 3, 4), Common::FabricConfigVersion(L"config")),
            0x100000001ULL);
        expect(RoundTrip(version) == version);

        auto ranges = RoundTrip(Common::VersionRangeCollection(5, 9));
        expect(!ranges.Contains(4));
        expect(ranges.Contains(5));
        expect(ranges.Contains(8));
        expect(!ranges.Contains(9));
    };

    "NestedFieldsRoundTrip"_test = []
    {
        Federation::NodeInstance node(Federation::NodeId(Common::LargeInteger(42, 17)), 99);
        expect(RoundTrip(node) == node);

        Common::ActivityDescription activity(Common::ActivityId(Common::Guid::NewGuid()), Common::ActivityType::ReplicaEvent);
        auto restoredActivity = RoundTrip(activity);
        expect(restoredActivity.ActivityId == activity.ActivityId);
        expect(restoredActivity.ActivityType == activity.ActivityType);

        ServiceModel::ServicePackageVersionInstance version(
            ServiceModel::ServicePackageVersion(
                ServiceModel::ApplicationVersion(ServiceModel::RolloutVersion(1, 2)),
                ServiceModel::RolloutVersion(3, 4)),
            5);
        expect(RoundTrip(version) == version);
    };

    "PackageVersionPreservesUnsignedFieldsAcrossTextAndEnvironment"_test = []
    {
        using ServiceModel::ServicePackageVersionInstance;
        ServicePackageVersionInstance version;
        std::wstring const text = L"2147483648.2:3.4:4294967297";
        expect(ServicePackageVersionInstance::FromString(text, version).IsSuccess()) << fatal;
        expect(version.ToString() == text);
        expect(RoundTrip(version) == version);

        Common::EnvironmentMap environment;
        version.ToEnvironmentMap(environment);
        ServicePackageVersionInstance restored;
        expect(ServicePackageVersionInstance::FromEnvironmentMap(environment, restored).IsSuccess()) << fatal;
        expect(restored == version);

        for (auto invalid : {L"1.2:3.4", L"1.x:3.4:5", L"1.2:3.4:x"})
        {
            auto error = ServicePackageVersionInstance::FromString(invalid, restored);
            expect(error.IsError(Common::ErrorCodeValue::InvalidArgument));
            expect(restored == version);
        }
    };
}
