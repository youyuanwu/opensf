module;

#include "AsyncCallback.h"
#include "Common/EnumJsonSerializer.h"
#include "Common/JsonReaderHelper.h"

export module opensf.common.json;
import std;

// Clang 21 crashes evaluating vector<int> initializers in importers unless
// the destructor used by the intrinsic JSON visitor is instantiated here.
template std::vector<int>::~vector();

export namespace Common
{
    using ::Common::EnumJsonSerializer;
    using ::Common::IFabricJsonSerializable;
    using ::Common::JsonHelper;
    using ::Common::JsonReaderVisitor;
    using ::Common::JsonSerializerFlags;
    using ::Common::JsonWriterVisitor;
}

export namespace opensf
{
    Common::ErrorCode serialize_json(
        Common::IFabricJsonSerializable & object,
        std::wstring & json,
        Common::JsonSerializerFlags flags = Common::JsonSerializerFlags::Default)
    {
        return Common::JsonHelper::Serialize(object, json, flags);
    }

    Common::ErrorCode deserialize_json(
        Common::IFabricJsonSerializable & object,
        std::wstring const & json,
        Common::JsonSerializerFlags flags = Common::JsonSerializerFlags::Default)
    {
        return Common::JsonHelper::Deserialize(object, json, flags);
    }
}
