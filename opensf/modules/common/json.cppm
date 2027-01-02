module;

#include "Common/ByteBufferTypes.h"
#include "Common/ErrorCode.h"

// Public SF JSON API: selects direct bindings or legacy dispatch by model type.
export module opensf.common.json;
import std;

import opensf.json;
export import opensf.common.json.wire;
export import opensf.common.json.legacy;

namespace opensf
{
    template<class T>
    concept reflected_json = requires { T::json_fields; } || requires { requires T::json_reflected; };

    template<class T>
    auto json_text(T & object, Common::JsonSerializerFlags flags)
        -> std::expected<std::wstring, json::error>
    {
        if constexpr (reflected_json<T>)
        {
            return json::write_wire(object, flags);
        }
        else
        {
            return json::legacy::write(object, flags);
        }
    }
}

export namespace opensf
{
    template<class T, class Output>
    Common::ErrorCode serialize_json(T & object, Output & output,
        Common::JsonSerializerFlags flags = Common::JsonSerializerFlags::Default)
    {
        auto text = json_text(object, flags);
        if (!text) { return Common::ErrorCodeValue::SerializationError; }
        if constexpr (std::same_as<Output, std::wstring>)
        {
            output = std::move(*text);
        }
        else
        {
            auto bytes = json::wire::to_utf8(*text);
            if (!bytes) { return Common::ErrorCodeValue::SerializationError; }
            output = std::make_unique<Common::ByteBuffer>(std::from_range, std::as_bytes(std::span(*bytes)));
        }
        return Common::ErrorCode::Success();
    }

    template<class T>
    Common::ErrorCode deserialize_json(T & object, std::string_view bytes,
        Common::JsonSerializerFlags flags = Common::JsonSerializerFlags::Default)
    {
        if constexpr (reflected_json<T>)
        {
            if (json::read_wire(object, bytes)) { return Common::ErrorCodeValue::SerializationError; }
        }
        else if (!json::legacy::read(object, bytes, flags))
        {
            return Common::ErrorCodeValue::SerializationError;
        }
        return Common::ErrorCode::Success();
    }

    template<class T>
    Common::ErrorCode deserialize_json(T & object, std::wstring_view text,
        Common::JsonSerializerFlags flags = Common::JsonSerializerFlags::Default)
    {
        if (text.contains(L'\0')) { return Common::ErrorCodeValue::SerializationError; }
        auto bytes = json::wire::to_utf8(text);
        if (!bytes) { return Common::ErrorCodeValue::SerializationError; }
        return deserialize_json(object, std::string_view(*bytes), flags);
    }

    template<class T>
    Common::ErrorCode deserialize_json(T & object, Common::ByteBufferUPtr const & bytes,
        Common::JsonSerializerFlags flags = Common::JsonSerializerFlags::Default)
    {
        if (!bytes || bytes->empty()) { return Common::ErrorCodeValue::SerializationError; }
        return deserialize_json(object, std::string_view(reinterpret_cast<char const *>(bytes->data()), bytes->size()), flags);
    }
}
