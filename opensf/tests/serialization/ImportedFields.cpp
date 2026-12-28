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
}

std::vector<unsigned char> RoundTripImportedWords(std::vector<unsigned char> & bytes)
{
    ImportedWords words;
    std::vector<unsigned char> result;
    if (!Common::FabricSerializer::Deserialize(words, bytes).IsSuccess()) return {};
    if (!Common::FabricSerializer::Serialize(&words, result).IsSuccess()) return {};
    return result;
}
