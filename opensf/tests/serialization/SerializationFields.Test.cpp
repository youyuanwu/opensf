#include "Common/ActivityDescription.h"
#include "Common/EnvironmentMap.h"
#include "Common/ErrorCode.h"
#include "Common/FabricSerializer.h"
#include "Common/SizeEstimatorHelper.h"
#include "ServiceModel/ServicePackageVersionInstance.h"
#include "ServiceModel/federation/NodeInstance.h"

import boost.ut;

DEFINE_USER_MAP_UTILITY(uint64, std::wstring)

std::vector<byte> RoundTripImportedWords(std::vector<byte> & bytes);
std::vector<byte> RoundTripImportedMap(std::vector<byte> & bytes);
std::vector<byte> RoundTripImportedIdMap(std::vector<byte> & bytes);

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
        uint64 high;
        uint64 low;
        FABRIC_FIELDS_02(high, low);
    };

    struct SingleWord : Serialization::FabricSerializable
    {
        uint64 high;
        FABRIC_FIELDS_01(high);
    };

    struct StringMapRecord : Serialization::FabricSerializable
    {
        std::map<std::wstring, std::wstring> entries;
        FABRIC_FIELDS_01(entries);
    };

    struct IdMapRecord : Serialization::FabricSerializable
    {
        std::map<uint64, std::wstring> entries;
        FABRIC_FIELDS_01(entries);
    };

    std::vector<byte> Serialize(Serialization::FabricSerializable const & value)
    {
        std::vector<byte> bytes;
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

    "ImportedStringMapPreservesHeaderEncoding"_test = []
    {
        StringMapRecord record;
        record.entries = {{L"network", L"\u03a9"}, {L"package", L""}};
        auto bytes = Serialize(record);
        expect(RoundTripImportedMap(bytes) == bytes);
    };

    "ImportedUserMapPreservesHeaderEncoding"_test = []
    {
        IdMapRecord record;
        record.entries = {{0, L""}, {0x100000001ULL, L"replica"}};
        auto bytes = Serialize(record);
        expect(RoundTripImportedIdMap(bytes) == bytes);
    };

    "MissingTrailingFieldPreservesDefault"_test = []
    {
        SingleWord original;
        original.high = 42;
        auto bytes = Serialize(original);
        IntegerWords expected;
        expected.high = original.high;
        expected.low = 123;
        expect(RoundTripImportedWords(bytes) == Serialize(expected));
    };

    "LargeIntegerPreservesHighThenLowEncoding"_test = []
    {
        IntegerWords words;
        words.high = 0x1122334455667788ULL;
        words.low = 0x8877665544332211ULL;
        auto bytes = Serialize(words);
        expect(RoundTripImportedWords(bytes) == bytes);

        IntegerRecord record;
        expect(Common::FabricSerializer::Deserialize(record, bytes).IsSuccess()) << fatal;
        expect(record.value == Common::LargeInteger(words.high, words.low));
        expect(Serialize(record) == bytes);
        expect(eq(Common::SizeEstimatorHelper::EvaluateDynamicSize(record.value), 2 * sizeof(uint64)));
        expect(eq(Common::SizeEstimatorHelper::EvaluateDynamicSize(Common::LargeInteger(0, 1)), sizeof(uint64)));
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
