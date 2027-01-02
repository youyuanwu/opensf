#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
#include "Common/Guid.h"
#include "Common/JsonUInt32.h"
#include "Common/StringUtility.h"

import opensf.json;

namespace Common
{
    template<class T> struct JsonWireCodec;

    template<class T> requires (std::same_as<T, std::uint8_t> || std::same_as<T, std::uint32_t>)
    struct JsonWireCodec<T>
    {
        using Input = JsonNumberInput;
        static bool Read(Input const & input, T & value) { return TryReadJsonUnsigned(input, value); }
        static T Write(T value) { return value; }
    };

    template<> struct JsonWireCodec<std::int64_t>
    {
        using Input = std::wstring;
        static bool Read(Input const & text, std::int64_t & value)
        {
            if (text.empty()) { value = 0; return true; }
            return TryParseInt64(text, value);
        }
        static std::wstring Write(std::int64_t value) { return StringUtility::ToWString(value); }
    };

    template<> struct JsonWireCodec<Guid>
    {
        using Input = std::wstring;
        static bool Read(Input const & text, Guid & value) { return Guid::TryParse(text, value); }
        static std::wstring Write(Guid const & value) { return value.ToString(); }
    };

    // Policy maps are written as Key/Value arrays. Object input must also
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
            return opensf::json::wire::converted<JsonWireCodec<std::remove_cv_t<T>>, T>{model.*Member};
        }
    };
}
