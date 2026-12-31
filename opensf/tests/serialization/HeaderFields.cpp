#include <cstdint>
#include "Common/ErrorCode.h"
#include "Common/FabricSerializationHelper.h"
#include "Common/FabricSerializerImpl.h"

import std;

DEFINE_USER_MAP_UTILITY(std::uint64_t, std::wstring)

namespace
{
    struct HeaderWords : Serialization::FabricSerializable
    {
        std::uint64_t high = 0;
        std::uint64_t low = 123;
        FABRIC_FIELDS_02(high, low);
    };

    struct HeaderMap : Serialization::FabricSerializable
    {
        std::map<std::wstring, std::wstring> entries;
        FABRIC_FIELDS_01(entries);
    };

    struct HeaderIdMap : Serialization::FabricSerializable
    {
        std::map<std::uint64_t, std::wstring> entries;
        FABRIC_FIELDS_01(entries);
    };
}

template <class Record>
static std::vector<std::byte> RoundTripHeader(std::vector<std::byte> & bytes)
{
    Record record;
    std::vector<std::byte> result;
    if (!Common::FabricSerializer::Deserialize(record, bytes).IsSuccess()) return {};
    if (!Common::FabricSerializer::Serialize(&record, result).IsSuccess()) return {};
    return result;
}

std::vector<std::byte> RoundTripHeaderWords(std::vector<std::byte> & bytes)
{
    return RoundTripHeader<HeaderWords>(bytes);
}

std::vector<std::byte> RoundTripHeaderMap(std::vector<std::byte> & bytes)
{
    return RoundTripHeader<HeaderMap>(bytes);
}

std::vector<std::byte> RoundTripHeaderIdMap(std::vector<std::byte> & bytes)
{
    return RoundTripHeader<HeaderIdMap>(bytes);
}
