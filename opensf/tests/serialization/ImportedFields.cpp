#include <map>
#include <string>
#include <vector>
#include "Common/IntegerTypes.h"
#include "Common/FabricSerialization.h"
#include "Common/ErrorCode.h"

#if defined(NT_ERROR) || defined(K_STATUS_SCOPE_END) || defined(STATUS_INSUFFICIENT_RESOURCES)
#error Serialization importers must not need NT or KTL status macros
#endif

import opensf.common.serialization;

namespace
{
    struct ImportedWords : Serialization::FabricSerializable
    {
        uint64 high = 0;
        uint64 low = 123;
        FABRIC_FIELDS_02(high, low);
    };

    struct ImportedMap : Serialization::FabricSerializable
    {
        std::map<std::wstring, std::wstring> entries;
        FABRIC_FIELDS_01(entries);
    };
}

template <class Record>
static std::vector<unsigned char> RoundTripImported(std::vector<unsigned char> & bytes)
{
    Record record;
    std::vector<unsigned char> result;
    if (!Common::FabricSerializer::Deserialize(record, bytes).IsSuccess()) return {};
    if (!Common::FabricSerializer::Serialize(&record, result).IsSuccess()) return {};
    return result;
}

std::vector<unsigned char> RoundTripImportedWords(std::vector<unsigned char> & bytes)
{
    return RoundTripImported<ImportedWords>(bytes);
}

std::vector<unsigned char> RoundTripImportedMap(std::vector<unsigned char> & bytes)
{
    return RoundTripImported<ImportedMap>(bytes);
}
