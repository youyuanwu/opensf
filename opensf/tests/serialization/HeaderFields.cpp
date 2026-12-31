#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "Common/ErrorCode.h"
#include "Common/FabricSerializationHelper.h"
#include "Common/FabricSerializerImpl.h"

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
static std::vector<unsigned char> RoundTripHeader(std::vector<unsigned char> & bytes)
{
    Record record;
    std::vector<unsigned char> result;
    if (!Common::FabricSerializer::Deserialize(record, bytes).IsSuccess()) return {};
    if (!Common::FabricSerializer::Serialize(&record, result).IsSuccess()) return {};
    return result;
}

std::vector<unsigned char> RoundTripHeaderWords(std::vector<unsigned char> & bytes)
{
    return RoundTripHeader<HeaderWords>(bytes);
}

std::vector<unsigned char> RoundTripHeaderMap(std::vector<unsigned char> & bytes)
{
    return RoundTripHeader<HeaderMap>(bytes);
}

std::vector<unsigned char> RoundTripHeaderIdMap(std::vector<unsigned char> & bytes)
{
    return RoundTripHeader<HeaderIdMap>(bytes);
}
