#pragma once

#include <cmath>
#include <concepts>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>
#include "Common/ByteBufferTypes.h"
#include "Common/DateTime.h"
#include "Common/FabricConfigVersion.h"
#include "Common/Guid.h"
#include "Common/JsonWire.h"
#include "Common/LargeInteger.h"
#include "Common/NamingUri.h"
#include "Common/Serializable.h"
#include "Common/StringLiteral.h"
#include "Common/StringUtility.h"
#include "Common/TimeSpan.h"
#include "Common/Uri.h"
#include "ServiceModel/federation/NodeId.h"

import opensf.json;

namespace Common
{
    template<auto Member> struct JsonNumberMember;

    // Bind SF's runtime property names and polymorphic models to a Glaze document.
    // Conditions apply only on output; absent and null input fields retain defaults.
    class JsonFields
    {
        using Value = opensf::json::wire::value;
        using Object = Value::object_t;
        using Array = Value::array_t;
        enum class Format { Default, Number, SimpleMap };

    public:
        template<class T>
        static bool Read(Value & document, T & model, JsonSerializerFlags flags)
        {
            return JsonFields(document, flags, true).Transfer(document, model);
        }

        template<class T>
        static bool Write(Value & document, T & model, JsonSerializerFlags flags)
        {
            return JsonFields(document, flags, false).Transfer(document, model);
        }

        template<class T>
        void Field(WStringLiteral name, T & field, bool include = true)
        {
            Property(name, field, include, Format::Default);
        }

        template<class T>
        void Number(WStringLiteral name, T & field, bool include = true)
        {
            Property(name, field, include, Format::Number);
        }

        template<class T>
        void SimpleMap(WStringLiteral name, std::map<std::wstring, T> & field, bool include = true)
        {
            Property(name, field, include, Format::SimpleMap);
        }

        template<class T>
        void Enum(WStringLiteral name, T & field, bool include = true)
        {
            if (reading_ || !(flags_ & JsonSerializerFlags::EnumInStringFormat))
            {
                Field(name, field, include);
            }
            else if (include)
            {
                std::wstring text;
                if (!EnumToWString(field, text).IsSuccess()) { valid_ = false; return; }
                Field(name, text);
            }
        }

        void Constant(WStringLiteral name, std::wstring text, bool include)
        {
            if (!reading_) { Field(name, text, include); }
        }

        // Message bodies can also be reached through their virtual HTTP interface.
        template<class T, class Tuple>
        void Reflect(T & model, Tuple const & metadata)
        {
            [&]<std::size_t... I>(std::index_sequence<I...>) {
                (ReflectedField(model, std::get<2 * I>(metadata), std::get<2 * I + 1>(metadata)), ...);
            }(std::make_index_sequence<std::tuple_size_v<Tuple> / 2>{});
        }

    private:
        template<auto Member> friend struct JsonNumberMember;

        JsonFields(Value & document, JsonSerializerFlags flags, bool reading)
            : document_(document), flags_(flags), reading_(reading) {}

        template<class T>
        void Property(WStringLiteral name, T & field, bool include, Format format)
        {
            if (!valid_ || (!reading_ && (!include || IsNull(field)))) { return; }
            auto key = opensf::json::wire::to_utf8({name.begin(), name.size()});
            if (!key) { valid_ = false; return; }
            Bind(std::move(*key), field, format);
        }

        template<class T>
        void Bind(std::string key, T & field, Format format)
        {
            auto & object = document_.get_object();
            if (!reading_)
            {
                valid_ = Transfer(object[std::move(key)], field, format);
                return;
            }
            for (auto & [entry, value] : object)
            {
                if (entry == key && !value.is_null() && !Transfer(value, field, format))
                {
                    valid_ = false;
                    return;
                }
            }
        }

        static bool IsNull(auto const &) { return false; }
        template<class T> static bool IsNull(std::shared_ptr<T> const & p) { return !p; }
        template<class T> static bool IsNull(std::unique_ptr<T> const & p) { return !p; }

        // Dynamic parents (e.g. upgrades) use the same names and members as
        // the direct Glaze binding, with the existing SF scalar conversions.
        template<class T, auto Getter>
        void ReflectedField(T & model, char const * name, JsonOutputMember<Getter>)
        {
            if (valid_ && !reading_)
            {
                auto field = Getter(model);
                Bind(name, field, Format::Default);
            }
        }

        template<class T, auto Member>
        void ReflectedField(T & model, char const * name, JsonNumberMember<Member>)
        {
            if (valid_) { Bind(name, model.*Member, Format::Number); }
        }

        template<class T, auto Member>
        void ReflectedField(T & model, char const * name, JsonFlagsMember<Member>)
        {
            if (!valid_) { return; }
            auto & flags = model.*Member;
            auto number = static_cast<std::int32_t>(flags);
            Bind(name, number, Format::Default);
            if (reading_ && valid_) { flags = static_cast<std::remove_cvref_t<decltype(flags)>>(number); }
        }

        template<class T, class Member>
        void ReflectedField(T & model, char const * name, Member member)
        {
            if (!valid_) { return; }
            if constexpr (requires { T::json_skip(name); })
            {
                if (!reading_ && T::json_skip(name)) { return; }
            }
            if constexpr (requires { Member::include(model); })
            {
                if (!Member::selected(model) || (!reading_ && !Member::include(model))) { return; }
            }
            auto & field = [&]() -> auto & {
                if constexpr (std::is_member_object_pointer_v<Member>) { return model.*member; }
                else if constexpr (requires { Member::pointer; }) { return model.*Member::pointer; }
                else { return member(model); }
            }();
            using FieldType = std::remove_cvref_t<decltype(field)>;
            if constexpr (std::is_enum_v<FieldType>)
            {
                if (!reading_ && (flags_ & EnumInStringFormat))
                {
                    std::wstring text;
                    if (!EnumToWString(field, text).IsSuccess()) { valid_ = false; return; }
                    Bind(name, text, Format::Default);
                    return;
                }
            }
            if (reading_ || !IsNull(field))
            {
                constexpr auto format = requires { Member::simpleMap; } ? Format::SimpleMap : Format::Default;
                Bind(name, field, format);
            }
        }

        template<class T> requires (requires (T & model, JsonFields & fields) { model.JsonProperties(fields); } ||
                                    requires { T::json_fields; })
        bool Transfer(Value & value, T & model, Format = {})
        {
            if (reading_ && !value.is_object()) { return false; }
            if (!reading_) { value.data.emplace<Object>(); }
            JsonFields fields(value, flags_, reading_);
            if constexpr (requires { T::json_fields; }) { fields.Reflect(model, T::json_fields); }
            else { model.JsonProperties(fields); }
            return fields.valid_;
        }

        bool Transfer(Value & value, std::wstring & text, Format = {})
        {
            if (!reading_)
            {
                auto encoded = opensf::json::wire::to_utf8(std::wstring_view(text).substr(0, text.find(L'\0')));
                if (!encoded) { return false; }
                value.data = std::move(*encoded);
                return true;
            }
            if (value.is_number())
            {
                text = StringUtility::ToWString(value.as_number());
                return true;
            }
            if (!value.is_string()) { return false; }
            auto const & bytes = value.get_string();
            auto decoded = opensf::json::wire::from_utf8(std::string_view(bytes).substr(0, bytes.find('\0')));
            if (!decoded) { return false; }
            text = std::move(*decoded);
            return true;
        }

        bool Transfer(Value & value, bool & field, Format = {})
        {
            if (!reading_) { value = field; return true; }
            if (!value.is_boolean()) { return false; }
            field = value.get<bool>();
            return true;
        }

        bool ReadNumber(Value & value, double & number)
        {
            if (value.is_number()) { number = value.as_number(); }
            else
            {
                std::wstring text;
                if (!Transfer(value, text)) { return false; }
                number = 0;
                if (!text.empty() && !StringUtility::TryFromWString(text, number)) { return false; }
            }
            return std::isfinite(number);
        }

        bool Transfer(Value & value, double & field, Format = {})
        {
            if (reading_) { return ReadNumber(value, field); }
            value = field;
            return std::isfinite(field);
        }

        template<std::integral T>
        bool Transfer(Value & value, T & field, Format format = {})
        {
            if constexpr (sizeof(T) == 8)
            {
                if (format != Format::Number)
                {
                    std::wstring text;
                    if (!reading_) { text = StringUtility::ToWString(field); }
                    if (!Transfer(value, text)) { return false; }
                    if (!reading_) { return true; }
                    if (text.empty()) { field = 0; return true; }
                    return StringUtility::TryFromWString(text, field);
                }
                if (reading_)
                {
                    if (auto n = value.get_if<std::uint64_t>()) { return AssignInteger(*n, field); }
                    if (auto n = value.get_if<std::int64_t>()) { return AssignInteger(*n, field); }
                }
            }
            if (!reading_) { value = field; return true; }
            double number{};
            if (!ReadNumber(value, number) || number < std::numeric_limits<T>::lowest()) { return false; }
            if constexpr (sizeof(T) == 8)
            {
                if (number >= std::ldexp(1.0, std::numeric_limits<T>::digits)) { return false; }
            }
            else if (number > (std::numeric_limits<T>::max)()) { return false; }
            field = static_cast<T>(number);
            return true;
        }

        static bool AssignInteger(auto number, auto & field)
        {
            using T = std::remove_reference_t<decltype(field)>;
            if (!std::in_range<T>(number)) { return false; }
            field = static_cast<T>(number);
            return true;
        }

        bool Transfer(Value & value, std::byte & field, Format = {})
        {
            auto number = reading_ ? 0 : std::to_integer<std::int32_t>(field);
            if (!Transfer(value, number)) { return false; }
            if (reading_) { field = static_cast<std::byte>(number); }
            return true;
        }

        template<class T> requires std::is_enum_v<T>
        bool Transfer(Value & value, T & field, Format = {})
        {
            std::int32_t number{};
            if (!reading_) { number = static_cast<std::int32_t>(field); }
            if (reading_ && value.is_string())
            {
                std::wstring text;
                if (!Transfer(value, text)) { return false; }
                if (WStringToEnum(text, field).IsSuccess()) { return true; }
                if (!StringUtility::TryFromWString(text, number)) { return false; }
            }
            else if (!Transfer(value, number)) { return false; }
            if (reading_) { field = static_cast<T>(number); }
            return true;
        }

        template<class T> requires (std::same_as<T, Guid> || std::same_as<T, LargeInteger> ||
            std::derived_from<T, Uri> || std::same_as<T, FabricConfigVersion>)
        bool Transfer(Value & value, T & field, Format = {})
        {
            if (!reading_)
            {
                auto text = field.ToString();
                return Transfer(value, text);
            }
            std::wstring text;
            if (!value.is_string() || !Transfer(value, text)) { return false; }
            if constexpr (std::same_as<T, FabricConfigVersion>) { return T::FromString(text, field).IsSuccess(); }
            else { return T::TryParse(text, field); }
        }

        bool Transfer(Value & value, Federation::NodeId & field, Format = {})
        {
            if (reading_ && !value.is_object()) { return false; }
            if (!reading_) { value.data.emplace<Object>(); }
            JsonFields fields(value, flags_, reading_);
            LargeInteger id = reading_ ? LargeInteger() : field.IdValue;
            fields.Field(L"Id", id);
            if (fields.valid_ && reading_) { field = Federation::NodeId(id); }
            return fields.valid_;
        }

        bool Transfer(Value & value, DateTime & field, Format = {})
        {
            if (!reading_)
            {
                auto text = JsonWireCodec<DateTime>::Write(field, flags_);
                return text && Transfer(value, *text);
            }
            std::wstring text;
            return Transfer(value, text) && JsonWireCodec<DateTime>::Read(text, field);
        }

        bool Transfer(Value & value, TimeSpan & field, Format = {})
        {
            if (!reading_)
            {
                auto text = JsonWireCodec<TimeSpan>::Write(field, flags_);
                return text && Transfer(value, *text);
            }
            std::wstring text;
            return Transfer(value, text) && JsonWireCodec<TimeSpan>::Read(std::move(text), field);
        }

        template<class T>
        bool Transfer(Value & value, std::shared_ptr<T> & field, Format = {})
        {
            if (!reading_) { return field && Transfer(value, *field); }
            auto item = std::make_shared<T>();
            if constexpr (requires { T::JsonTypeActivator(0); })
            {
                if (!value.is_object()) { return false; }
                auto & members = value.get_object();
                if (!members.empty() && (members.begin()->first == "Kind" || members.begin()->first == "kind"))
                {
                    if (!Transfer(value, *item)) { return false; }
                    item = std::dynamic_pointer_cast<T>(T::JsonTypeActivator(item->GetActivatorDiscriminatorValue()));
                    if (!item) { return false; }
                }
            }
            if (!Transfer(value, *item)) { return false; }
            field = std::move(item);
            return true;
        }

        template<class T>
        bool Transfer(Value & value, std::unique_ptr<T> & field, Format = {})
        {
            if (!reading_) { return field && Transfer(value, *field); }
            auto item = std::make_unique<T>();
            if (!Transfer(value, *item)) { return false; }
            field = std::move(item);
            return true;
        }

        template<class T>
        bool Transfer(Value & value, std::vector<T> & field, Format = {})
        {
            if (!reading_)
            {
                auto & array = value.data.emplace<Array>();
                array.reserve(field.size());
                for (auto & item : field)
                {
                    if (!IsNull(item) && !Transfer(array.emplace_back(), item)) { return false; }
                }
                return true;
            }
            if (!value.is_array()) { return false; }
            for (auto & entry : value.get_array())
            {
                T item{};
                if (!Transfer(entry, item)) { return false; }
                field.push_back(std::move(item));
            }
            return true;
        }

        template<class K, class T>
        bool Transfer(Value & value, std::map<K, T> & field, Format format = {})
        {
            if constexpr (std::same_as<K, std::wstring>)
            {
                if (reading_ && value.is_object())
                {
                    for (auto & [name, entry] : value.get_object())
                    {
                        auto key = opensf::json::wire::from_utf8(name);
                        T item{};
                        if (!key || !Transfer(entry, item)) { return false; }
                        field.try_emplace(std::move(*key), std::move(item));
                    }
                    return true;
                }
                if (!reading_ && format == Format::SimpleMap)
                {
                    auto & object = value.data.emplace<Object>();
                    for (auto & [name, item] : field)
                    {
                        if (IsNull(item)) { continue; }
                        auto key = opensf::json::wire::to_utf8(name);
                        if (!key || !Transfer(object[std::move(*key)], item)) { return false; }
                    }
                    return true;
                }
            }
            if (!reading_)
            {
                auto & array = value.data.emplace<Array>();
                array.reserve(field.size());
                for (auto & [name, item] : field)
                {
                    auto & entry = array.emplace_back();
                    entry.data.emplace<Object>();
                    JsonFields fields(entry, flags_, false);
                    auto key = name;
                    fields.Field(L"Key", key);
                    fields.Field(L"Value", item);
                    if (!fields.valid_) { return false; }
                }
                return true;
            }
            if (!value.is_array()) { return false; }
            for (auto & entry : value.get_array())
            {
                if (!entry.is_object()) { return false; }
                JsonFields fields(entry, flags_, true);
                K key{};
                T item{};
                fields.Field(L"Key", key);
                fields.Field(L"Value", item);
                if (!fields.valid_) { return false; }
                field.try_emplace(std::move(key), std::move(item));
            }
            return true;
        }

        Value & document_;
        JsonSerializerFlags flags_;
        bool reading_;
        bool valid_ = true;
    };

    // Numeric fields still accept enum names and quoted numbers. Use the
    // original token type so large unquoted integers never pass through double.
    template<auto Member>
    struct JsonNumberMember
    {
        using Input = opensf::json::wire::value;

        static bool Read(Input && input, auto & field)
        {
            return JsonFields(input, JsonSerializerFlags::Default, true).Transfer(input, field, JsonFields::Format::Number);
        }

        static auto Write(auto field)
        {
            if constexpr (std::is_enum_v<decltype(field)>) { return static_cast<std::int32_t>(field); }
            else { return field; }
        }

        constexpr auto operator()(auto & model) const
        {
            using T = std::remove_reference_t<decltype((model.*Member))>;
            return opensf::json::wire::converted<JsonNumberMember, T>{model.*Member};
        }
    };

    // Only polymorphic entries in fixed models need the runtime Kind activator.
    template<class T> requires (std::derived_from<T, IFabricJsonSerializable> && !requires { T::json_fields; })
    struct JsonWireCodec<std::shared_ptr<T>>
    {
        using Input = opensf::json::wire::value;
        static bool Read(Input && input, std::shared_ptr<T> & value)
        {
            return JsonFields::Read(input, value, JsonSerializerFlags::Default);
        }
        static std::optional<Input> Write(std::shared_ptr<T> const & value, unsigned flags)
        {
            Input result;
            if (!value || !JsonFields::Write(result, *value, static_cast<JsonSerializerFlags>(flags)))
            {
                return std::nullopt;
            }
            return result;
        }
    };

    template<class T> requires (std::derived_from<T, IFabricJsonSerializable> ||
        (std::same_as<T, std::shared_ptr<typename T::element_type>> &&
         std::derived_from<typename T::element_type, IFabricJsonSerializable>))
    struct JsonWireCodec<std::vector<T>>
    {
        using Input = opensf::json::wire::value;
        static bool Read(Input && input, std::vector<T> & values)
        {
            return JsonFields::Read(input, values, JsonSerializerFlags::Default);
        }
        static std::optional<Input> Write(std::vector<T> const & values, unsigned flags)
        {
            Input result;
            auto & array = result.data.emplace<Input::array_t>();
            array.reserve(values.size());
            for (auto item : values)
            {
                if constexpr (!std::derived_from<T, IFabricJsonSerializable>)
                {
                    if (!item) { continue; }
                }
                if (!JsonFields::Write(array.emplace_back(), item, static_cast<JsonSerializerFlags>(flags)))
                {
                    return std::nullopt;
                }
            }
            return result;
        }
    };
}
