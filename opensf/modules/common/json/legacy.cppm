module;

#include "../AsyncCallback.h"
#include "Common/JsonFields.h"

// Compatibility layer for virtual JSON dispatch and runtime Kind activation.
export module opensf.common.json.legacy;
import std;
import opensf.json;

export namespace Common
{
    using ::Common::IFabricJsonSerializable;
    using ::Common::JsonFields;
    using ::Common::JsonSerializerFlags;
}

export namespace opensf::json::legacy
{
    template<class T>
    auto write(T & object, Common::JsonSerializerFlags flags) -> std::expected<std::wstring, error>
    {
        wire::value document;
        if (!Common::JsonFields::Write(document, object, flags))
        {
            return std::unexpected(error{.ec = error_code::syntax_error});
        }
        return wire::stringify(document);
    }

    template<class T>
    bool read(T & object, std::string_view bytes, Common::JsonSerializerFlags flags)
    {
        wire::value document;
        return wire::parse(document, bytes) && Common::JsonFields::Read(document, object, flags);
    }
}

export namespace opensf
{
    template<class T>
    Common::ErrorCode deserialize_json_stream(std::vector<T> & output, std::string_view input)
    {
        while (!input.empty())
        {
            auto start = input.find_first_not_of(" \t\r\n");
            if (start == std::string_view::npos) { break; }
            input.remove_prefix(start);
            json::wire::value document;
            T item{};
            if (!json::wire::parse_next(document, input) ||
                !Common::JsonFields::Read(document, item, Common::JsonSerializerFlags::Default))
            {
                return Common::ErrorCodeValue::SerializationError;
            }
            output.push_back(std::move(item));
        }
        return Common::ErrorCode::Success();
    }
}
