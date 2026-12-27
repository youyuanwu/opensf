module;

#include "AsyncCallback.h"
#include "Common/EnumJsonSerializer.h"
#include "Common/JsonReaderHelper.h"
#include "Common/JsonWriter.h"

export module opensf.common.json;

export namespace Common
{
    using ::Common::IFabricJsonSerializable;
    using ::Common::JsonSerializerFlags;
}

// Keep the delayed JsonHelper templates and their COM dependencies inside the module.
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
