#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
#include "Common/DateTime.h"
#include "Common/Guid.h"
#include "Common/JsonUInt32.h"
#include "Common/Serializable.h"
#include "Common/StringUtility.h"
#include "Common/TimeSpan.h"
#include "Common/Uri.h"
#include "Common/VariableArgument.h"
#include "ServiceModel/federation/NodeId.h"

import opensf.json;

namespace Common
{
    template<class T> struct JsonWireCodec;

    // Decode into a fresh pointer rather than mutating an existing shared object.
    template<class Pointer>
    struct JsonPointerCodec
    {
        using Input = Pointer;
        static bool Read(Input && input, Input & value) { value = std::move(input); return true; }
        // A const smart pointer still dereferences to T&. Preserve the writer's
        // const view so nested JsonConditionalMember predicates run.
        static auto const * Write(Input const & value) { return value.get(); }
    };

    template<class T> requires (std::same_as<T, bool> || std::same_as<T, std::wstring> || requires { T::json_fields; })
    struct JsonWireCodec<std::shared_ptr<T>> : JsonPointerCodec<std::shared_ptr<T>> {};

    template<class T> requires requires { T::json_fields; }
    struct JsonWireCodec<std::unique_ptr<T>> : JsonPointerCodec<std::unique_ptr<T>> {};

    template<class T> requires std::derived_from<T, Uri>
    struct JsonWireCodec<T>
    {
        using Input = std::wstring;
        static bool Read(Input const & text, T & value) { return T::TryParse(text, value); }
        static std::wstring Write(T const & value) { return value.ToString(); }
    };

    template<class T> requires (std::same_as<T, std::uint8_t> || std::same_as<T, std::uint32_t>)
    struct JsonWireCodec<T>
    {
        using Input = JsonNumberInput;
        static bool Read(Input const & input, T & value) { return TryReadJsonUnsigned(input, value); }
        static T Write(T value) { return value; }
    };

    template<std::signed_integral T> requires (sizeof(T) == sizeof(std::int32_t))
    struct JsonWireCodec<T>
    {
        using Input = JsonNumberInput;
        static bool Read(Input const & input, T & value)
        {
            double number{};
            if (!TryReadJsonNumber(input, number) || number < INT32_MIN || number > INT32_MAX) { return false; }
            value = static_cast<T>(number);
            return true;
        }
        static T Write(T value) { return value; }
    };

    template<class T> requires (std::same_as<T, std::int32_t> || std::same_as<T, std::uint32_t> ||
                                std::same_as<T, std::int64_t>)
    struct JsonWireCodec<std::optional<T>>
    {
        using Input = typename JsonWireCodec<T>::Input;
        static bool Read(Input const & input, std::optional<T> & value)
        {
            T number{};
            if (!JsonWireCodec<T>::Read(input, number)) { return false; }
            value = number;
            return true;
        }
    };

    template<> struct JsonWireCodec<std::vector<std::byte>>
    {
        using Input = std::vector<JsonNumberInput>;
        static bool Read(Input const & input, std::vector<std::byte> & value)
        {
            for (auto const & item : input)
            {
                std::int32_t number{};
                if (!JsonWireCodec<std::int32_t>::Read(item, number)) { return false; }
                value.push_back(static_cast<std::byte>(number));
            }
            return true;
        }
        static std::vector<std::byte> const & Write(std::vector<std::byte> const & value) { return value; }
    };

    template<class T> requires (std::same_as<T, std::int64_t> || std::same_as<T, std::uint64_t>)
    struct JsonWireCodec<T>
    {
        using Input = std::wstring;
        static bool Read(Input const & text, T & value)
        {
            if (text.empty()) { value = 0; return true; }
            return StringUtility::TryFromWString(text, value);
        }
        static std::wstring Write(T value) { return StringUtility::ToWString(value); }
    };

    template<> struct JsonWireCodec<Guid>
    {
        using Input = std::wstring;
        static bool Read(Input const & text, Guid & value) { return Guid::TryParse(text, value); }
        static std::wstring Write(Guid const & value) { return value.ToString(); }
    };

    template<> struct JsonWireCodec<double>
    {
        using Input = JsonNumberInput;
        static bool Read(Input const & input, double & value) { return TryReadJsonNumber(input, value); }
        static std::optional<double> Write(double value, unsigned)
        {
            if (!std::isfinite(value)) { return std::nullopt; }
            return value;
        }
    };

    template<> struct JsonWireCodec<Federation::NodeId>
    {
        struct Input { std::optional<std::wstring> Id; };
        struct Output { std::wstring Id; };
        static bool Read(Input const & input, Federation::NodeId & value)
        {
            if (input.Id) { return Federation::NodeId::TryParse(*input.Id, value); }
            value = Federation::NodeId{};
            return true;
        }
        static Output Write(Federation::NodeId const & value) { return {value.ToString()}; }
    };

    template<> struct JsonWireCodec<DateTime>
    {
        using Input = std::wstring;
        static bool Read(Input const & text, DateTime & value)
        {
            if (!text.empty() && DateTime::TryParse(text, value)) { return true; }
            std::int64_t ticks{};
            if (!text.empty() && !TryParseInt64(text, ticks)) { return false; }
            value = DateTime(ticks);
            return true;
        }
        static std::optional<std::wstring> Write(DateTime value, unsigned flags)
        {
            return flags & DateTimeInIsoFormat ? value.ToIsoString() : StringUtility::ToWString(value.get_Ticks());
        }
    };

    template<> struct JsonWireCodec<TimeSpan>
    {
        using Input = std::wstring;
        static bool Read(Input && text, TimeSpan & value)
        {
            if (text.empty() || TimeSpan::TryFromIsoString(text, value)) { return true; }
            std::int64_t millis{};
            if (!StringUtility::TryFromWString(text, millis)) { return false; }
            value = TimeSpan::FromMilliseconds(static_cast<double>(millis));
            return true;
        }
        static std::optional<std::wstring> Write(TimeSpan const & value, unsigned flags)
        {
            return flags & DateTimeInIsoFormat ? value.ToIsoString() :
                StringUtility::ToWString<std::int64_t>(value.TotalMilliseconds());
        }
    };

    template<class T> requires std::is_enum_v<T>
    struct JsonWireCodec<T>
    {
        using Input = JsonNumberInput;
        using Output = std::variant<std::int32_t, std::wstring>;
        static bool Read(Input const & input, T & value)
        {
            std::int32_t number{};
            if (auto text = std::get_if<std::wstring>(&input))
            {
                if (WStringToEnum(*text, value).IsSuccess()) { return true; }
                if (!StringUtility::TryFromWString(*text, number)) { return false; }
            }
            else
            {
                double raw = std::get<double>(input);
                if (!(raw >= INT32_MIN && raw <= INT32_MAX)) { return false; }
                number = static_cast<std::int32_t>(raw);
            }
            value = static_cast<T>(number);
            return true;
        }
        static std::optional<Output> Write(T value, unsigned flags)
        {
            if (!(flags & EnumInStringFormat)) { return static_cast<std::int32_t>(value); }
            std::wstring text;
            if (!EnumToWString(value, text).IsSuccess()) { return std::nullopt; }
            return text;
        }
    };

    // Numeric fields still accept enum names and quoted numbers. Preserve the
    // original token type so large unquoted integers never pass through double.
    struct JsonNumberCodec
    {
        using Input = opensf::json::wire::value;

        template<class T> requires (std::is_enum_v<T> || std::same_as<T, double>)
        static bool Read(Input const & input, T & field)
        {
            if (input.is_number()) { return JsonWireCodec<T>::Read(input.as_number(), field); }
            if (!input.is_string()) { return false; }
            auto const & bytes = input.get_string();
            auto text = opensf::json::wire::from_utf8(std::string_view(bytes).substr(0, bytes.find('\0')));
            return text && JsonWireCodec<T>::Read(std::move(*text), field);
        }

        template<std::integral T>
        static bool Read(Input const & input, T & field)
        {
            if constexpr (sizeof(T) == 8)
            {
                auto assign = [&](auto number) {
                    if (!std::in_range<T>(number)) { return false; }
                    field = static_cast<T>(number);
                    return true;
                };
                if (auto n = input.get_if<std::uint64_t>()) { return assign(*n); }
                if (auto n = input.get_if<std::int64_t>()) { return assign(*n); }
            }
            double number{};
            if (!Read(input, number) || number < std::numeric_limits<T>::lowest()) { return false; }
            if constexpr (sizeof(T) == 8)
            {
                if (number >= std::ldexp(1.0, std::numeric_limits<T>::digits)) { return false; }
            }
            else if (number > (std::numeric_limits<T>::max)()) { return false; }
            field = static_cast<T>(number);
            return true;
        }

        static auto Write(auto field)
        {
            if constexpr (std::is_enum_v<decltype(field)>) { return static_cast<std::int32_t>(field); }
            else { return field; }
        }
    };

    template<auto Member>
    struct JsonNumberMember
    {
        constexpr auto operator()(auto & model) const
        {
            using T = std::remove_reference_t<decltype((model.*Member))>;
            return opensf::json::wire::converted<JsonNumberCodec, T>{model.*Member};
        }
    };

    // Rolling updates use pointer presence as the update flag. Their enum
    // fields use SF's numeric Field format even when EnumInStringFormat is set.
    template<class T> requires (std::is_enum_v<T> || std::same_as<T, TimeSpan>)
    struct JsonWireCodec<std::shared_ptr<T>>
    {
        using Input = typename JsonWireCodec<T>::Input;
        static bool Read(Input && input, std::shared_ptr<T> & value)
        {
            auto item = std::make_shared<T>();
            if (!JsonWireCodec<T>::Read(std::move(input), *item)) { return false; }
            value = std::move(item);
            return true;
        }
        static auto Write(std::shared_ptr<T> const & value, unsigned flags)
        {
            using Output = decltype(JsonWireCodec<T>::Write(*value, flags));
            if (!value) { return Output{}; }
            return JsonWireCodec<T>::Write(*value, flags & ~EnumInStringFormat);
        }
    };

    // SF maps are written as Key/Value arrays. Object input must also
    // validate duplicate values, but only the first value for each key wins.
    template<class T>
    struct JsonWireCodec<std::map<std::wstring, T>>
    {
        using Map = std::map<std::wstring, T>;
        using Item = std::conditional_t<std::same_as<T, std::uint8_t>, JsonNumberInput, T>;
        struct Entry { std::wstring Key; Item Value; };
        struct Output { std::wstring const * Key; T const * Value; };
        using Object = opensf::json::wire::members<Item>;
        using Input = std::variant<Object, std::vector<Entry>>;

        static bool Insert(Map & map, std::wstring key, Item & item)
        {
            if constexpr (std::same_as<Item, JsonNumberInput>)
            {
                T value{};
                if (!TryReadJsonUnsigned(item, value)) { return false; }
                map.try_emplace(std::move(key), value);
            }
            else { map.try_emplace(std::move(key), std::move(item)); }
            return true;
        }

        static bool Read(Input && input, Map & map)
        {
            if (auto object = std::get_if<Object>(&input))
            {
                for (auto & [name, item] : *object)
                {
                    auto key = opensf::json::wire::from_utf8(name);
                    if (!key || !Insert(map, std::move(*key), item)) { return false; }
                }
            }
            else
            {
                for (auto & entry : std::get<std::vector<Entry>>(input))
                {
                    if (!Insert(map, std::move(entry.Key), entry.Value)) { return false; }
                }
            }
            return true;
        }

        static std::vector<Output> Write(Map const & map)
        {
            std::vector<Output> entries;
            entries.reserve(map.size());
            for (auto const & [key, item] : map) { entries.push_back({&key, &item}); }
            return entries;
        }
    };

    template<auto Member>
    struct JsonWireMember
    {
        static constexpr auto pointer = Member;

        constexpr auto operator()(auto & model) const
        {
            using T = std::remove_reference_t<decltype((model.*Member))>;
            using Value = std::remove_cv_t<T>;
            using Codec = std::conditional_t<std::same_as<Value, bool> || std::same_as<Value, std::wstring> ||
                std::same_as<Value, std::vector<std::wstring>> || requires {
                    requires std::same_as<Value, std::vector<typename Value::value_type>>;
                    Value::value_type::json_fields;
                } ||
                requires { Value::json_fields; }, void, JsonWireCodec<Value>>;
            return opensf::json::wire::converted<Codec, T>{model.*Member};
        }
    };

    template<auto Getter>
    struct JsonOutputMember
    {
        template<class T>
        constexpr auto operator()(T const & model) const
        {
            return opensf::json::wire::output<Getter, T>{model};
        }
    };

    // Bitmask fields use signed numbers, including when enum names are requested.
    template<auto Member>
    struct JsonFlagsMember
    {
        using Input = JsonNumberInput;

        static bool Read(Input const & input, auto & flags)
        {
            std::int32_t number{};
            if (!JsonWireCodec<std::int32_t>::Read(input, number)) { return false; }
            flags = static_cast<std::remove_cvref_t<decltype(flags)>>(number);
            return true;
        }

        static std::int32_t Write(auto flags) { return static_cast<std::int32_t>(flags); }

        constexpr auto operator()(auto & model) const
        {
            using T = std::remove_reference_t<decltype((model.*Member))>;
            return opensf::json::wire::converted<JsonFlagsMember, T>{model.*Member};
        }
    };

    // Include gates output only. Select chooses between API-specific names on both paths.
    template<auto Member, auto Include, auto Select = nullptr>
    struct JsonConditionalMember : JsonWireMember<Member>
    {
        static constexpr auto include = Include;
        static constexpr bool selected(auto const & model)
        {
            if constexpr (std::same_as<decltype(Select), std::nullptr_t>) { return true; }
            else { return Select(model); }
        }

        constexpr auto operator()(auto & model) const
        {
            auto field = JsonWireMember<Member>::operator()(model);
            field.skip = !selected(model);
            if constexpr (std::is_const_v<std::remove_reference_t<decltype(model)>>)
            {
                field.skip = field.skip || !include(model);
            }
            return field;
        }
    };

    // Simple maps accept the same two input shapes as SF maps but emit an object.
    template<class Map>
    struct JsonSimpleMapCodec : JsonWireCodec<Map>
    {
        static Map const & Write(Map const & map) { return map; }
    };

    template<auto Member, auto Include>
    struct JsonSimpleMapMember : JsonConditionalMember<Member, Include>
    {
        static constexpr bool simpleMap = true;

        constexpr auto operator()(auto & model) const
        {
            using Map = std::remove_reference_t<decltype((model.*Member))>;
            using Codec = JsonSimpleMapCodec<std::remove_cv_t<Map>>;
            bool skip = false;
            if constexpr (std::is_const_v<Map>) { skip = !Include(model); }
            return opensf::json::wire::converted<Codec, Map>{model.*Member, skip};
        }
    };

    // JsonFields binds aliases in declaration order. Glaze reads in document
    // order, so defer the preferred key until the rest of the object is read.
    // An object alias can supply a patch to merge only the members present.
    template<class Model, auto Member, opensf::json::wire::string_literal Preferred, class Patch = void>
    struct JsonAliasInput
    {
        Model & model;
        using Value = std::remove_cvref_t<decltype(model.*Member)>;
        std::conditional_t<std::is_void_v<Patch>, std::optional<Value>, Patch> preferred;

        template<std::size_t I>
        static constexpr auto binding()
        {
            if constexpr (I % 2 == 0) { return std::get<I>(Model::json_fields); }
            else if constexpr (std::string_view(std::get<I - 1>(Model::json_fields)) == Preferred.sv())
            {
                static_assert(std::get<I>(Model::json_fields).pointer == Member);
                if constexpr (std::is_void_v<Patch>) { return JsonWireMember<&JsonAliasInput::preferred>{}; }
                else { return &JsonAliasInput::preferred; }
            }
            else
            {
                return [](auto & input) -> decltype(auto) {
                    constexpr auto field = std::get<I>(Model::json_fields);
                    if constexpr (std::is_member_object_pointer_v<decltype(field)>) { return (input.model.*field); }
                    else { return field(input.model); }
                };
            }
        }

        static constexpr auto json_fields = []<std::size_t... I>(std::index_sequence<I...>) {
            return std::tuple{binding<I>()...};
        }(std::make_index_sequence<std::tuple_size_v<decltype(Model::json_fields)>>{});

        void apply()
        {
            if constexpr (std::is_void_v<Patch>)
            {
                if (preferred) { model.*Member = *preferred; }
            }
            else { preferred.apply(model.*Member); }
        }
    };
}
