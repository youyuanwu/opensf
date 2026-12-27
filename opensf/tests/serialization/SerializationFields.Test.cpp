#include <boost/test/unit_test.hpp>
#include "Common/ActivityDescription.h"
#include "Common/FabricSerializer.h"
#include "Common/SizeEstimatorHelper.h"
#include "ServiceModel/ServicePackageVersionInstance.h"
#include "ServiceModel/federation/NodeInstance.h"

import std;

namespace
{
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
        BOOST_REQUIRE(Common::FabricSerializer::Serialize(&value, bytes).IsSuccess());
        return bytes;
    }

    template <typename T>
    T RoundTrip(T const & value)
    {
        auto bytes = Serialize(value);
        T restored;
        BOOST_REQUIRE(Common::FabricSerializer::Deserialize(restored, bytes).IsSuccess());
        return restored;
    }
}

BOOST_AUTO_TEST_SUITE(SerializationFields)

BOOST_AUTO_TEST_CASE(LargeIntegerPreservesHighThenLowEncoding)
{
    IntegerWords words;
    words.high = 0x1122334455667788ULL;
    words.low = 0x8877665544332211ULL;
    auto bytes = Serialize(words);

    IntegerRecord record;
    BOOST_REQUIRE(Common::FabricSerializer::Deserialize(record, bytes).IsSuccess());
    BOOST_CHECK(record.value == Common::LargeInteger(words.high, words.low));
    BOOST_CHECK(Serialize(record) == bytes);
    BOOST_CHECK_EQUAL(Common::SizeEstimatorHelper::EvaluateDynamicSize(record.value), 2 * sizeof(uint64));
    BOOST_CHECK_EQUAL(Common::SizeEstimatorHelper::EvaluateDynamicSize(Common::LargeInteger(0, 1)), sizeof(uint64));
}

BOOST_AUTO_TEST_CASE(NestedFieldsRoundTrip)
{
    Federation::NodeInstance node(Federation::NodeId(Common::LargeInteger(42, 17)), 99);
    BOOST_CHECK(RoundTrip(node) == node);

    Common::ActivityDescription activity(Common::ActivityId(Common::Guid::NewGuid()), Common::ActivityType::ReplicaEvent);
    auto restoredActivity = RoundTrip(activity);
    BOOST_CHECK(restoredActivity.ActivityId == activity.ActivityId);
    BOOST_CHECK(restoredActivity.ActivityType == activity.ActivityType);

    ServiceModel::ServicePackageVersionInstance version(
        ServiceModel::ServicePackageVersion(
            ServiceModel::ApplicationVersion(ServiceModel::RolloutVersion(1, 2)),
            ServiceModel::RolloutVersion(3, 4)),
        5);
    BOOST_CHECK(RoundTrip(version) == version);
}

BOOST_AUTO_TEST_SUITE_END()
