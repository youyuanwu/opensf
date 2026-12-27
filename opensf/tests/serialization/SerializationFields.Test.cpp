#include "Common/ActivityDescription.h"
#include "Common/FabricSerializer.h"
#include "Common/SizeEstimatorHelper.h"
#include "ServiceModel/ServicePackageVersionInstance.h"
#include "ServiceModel/federation/NodeInstance.h"

import boost.ut;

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

    "LargeIntegerPreservesHighThenLowEncoding"_test = []
    {
        IntegerWords words;
        words.high = 0x1122334455667788ULL;
        words.low = 0x8877665544332211ULL;
        auto bytes = Serialize(words);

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
}
