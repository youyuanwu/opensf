module;

#include "AsyncCallback.h"
#include "Common/EnumJsonSerializer.h"
#include "Common/JsonFields.h"

export module opensf.common.json;
import std;

import opensf.json;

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
            json::wire::value document;
            if (!Common::JsonFields::Write(document, object, flags))
            {
                return std::unexpected(json::error{.ec = json::error_code::syntax_error});
            }
            return json::wire::stringify(document);
        }
    }
}

export namespace Common
{
    using ::Common::EnumJsonSerializer;
    using ::Common::IFabricJsonSerializable;
    using ::Common::JsonFields;
    using ::Common::JsonAliasInput;
    using ::Common::JsonConditionalMember;
    using ::Common::JsonFlagsMember;
    using ::Common::JsonNumberMember;
    using ::Common::JsonOutputMember;
    using ::Common::JsonSimpleMapMember;
    using ::Common::JsonWireMember;
    using ::Common::JsonSerializerFlags;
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
        else
        {
            json::wire::value document;
            if (!json::wire::parse(document, bytes) || !Common::JsonFields::Read(document, object, flags))
            {
                return Common::ErrorCodeValue::SerializationError;
            }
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
