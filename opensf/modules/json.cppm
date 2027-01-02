module;

#include <glaze/json/read.hpp>
#include <glaze/json/write.hpp>
#include <opensf/utf16.h>

export module opensf.json;
import std;

namespace opensf::json
{
    struct legacy_object_options : glz::opts
    {
        bool skip_null_members_on_read = true;
        bool validate_skipped = true;
    };

    inline constexpr legacy_object_options legacy_options{{.null_terminated = false, .error_on_unknown_keys = false}};
}

// Treat wide map keys as JSON strings rather than quoting serialized JSON.
template<>
struct glz::meta<std::wstring>
{
    using mimic = std::string;
};

template<class T> requires (T::json_omit_empty)
struct glz::meta<T>
{
    static constexpr bool skip_if(auto const& field, std::string_view, glz::meta_context)
    {
        if constexpr (requires { field.empty(); }) { return field.empty(); }
        return false;
    }
};

template<>
struct glz::from<glz::JSON, std::wstring>
{
    template<auto Options>
    static void op(std::wstring& value, auto& context, auto& it, auto end)
    {
        constexpr bool legacy = std::derived_from<decltype(Options), opensf::json::legacy_object_options>;
        // Common::JsonReaderVisitor also accepted numbers for wide string fields.
        if constexpr (legacy)
        {
            if (it != end && (*it == '-' || (*it >= '0' && *it <= '9')))
            {
                double number{};
                glz::parse<glz::JSON>::op<Options>(number, context, it, end);
                if (glz::parse_failed(context.error)) { return; }
                auto digits = std::to_string(static_cast<long double>(number));
                value.assign(digits.begin(), digits.end());
                return;
            }
        }

        std::string bytes;
        glz::parse<glz::JSON>::op<Options>(bytes, context, it, end);
        if (glz::parse_failed(context.error)) { return; }

        // The legacy IJsonReader returned null-terminated strings.
        std::string_view input = bytes;
        if constexpr (legacy) { input = input.substr(0, input.find('\0')); }
        auto text = opensf::utf16::from_utf8(input);
        if (!text)
        {
            context.error = glz::error_code::invalid_utf8;
            return;
        }
        value = std::move(*text);
    }
};

template<>
struct glz::to<glz::JSON, std::wstring>
{
    template<auto Options>
    static void op(std::wstring const& value, auto& context, auto& buffer, auto& index)
    {
        auto bytes = opensf::utf16::to_utf8(value);
        if (!bytes)
        {
            context.error = glz::error_code::unicode_escape_conversion_failure;
            context.custom_error_message = "Invalid UTF-16 string";
            return;
        }
        glz::serialize<glz::JSON>::op<Options>(*bytes, context, buffer, index);
    }
};

namespace opensf::json
{
    struct write_options : glz::opts
    {
        bool escape_control_characters = true;
    };

    export using error = glz::error_ctx;
    export using error_code = glz::error_code;

    export template<class T>
    [[nodiscard]] std::expected<std::string, error> write(T const& value)
    {
        return glz::write<write_options{}>(value);
    }

    std::expected<std::wstring, error> legacy_text(std::string_view bytes)
    {
        auto text = utf16::from_utf8(bytes);
        if (!text) { return std::unexpected(error{.ec = error_code::invalid_utf8}); }

        // Older SF readers require supplementary characters as two \uXXXX escapes.
        std::wstring result;
        result.reserve(text->size());
        for (auto c : *text)
        {
            if ((c & 0xf800) == 0xd800)
            {
                result += L"\\u";
                for (int shift = 12; shift >= 0; shift -= 4)
                {
                    result += L"0123456789abcdef"[(c >> shift) & 0xf];
                }
            }
            else
            {
                if (c == L'/') { result += L'\\'; }
                result += c;
            }
        }
        return result;
    }

    export template<class T>
    [[nodiscard]] std::expected<std::wstring, error> write_legacy_utf16(T const& value)
    {
        auto bytes = write(value);
        if (!bytes) { return std::unexpected(bytes.error()); }
        return legacy_text(*bytes);
    }

    template<class T, auto Options, class Context = glz::context>
    std::expected<T, error> read_as(auto document)
    {
        T value{};
        Context context{};
        if (auto result = glz::read<Options>(value, document, context))
        {
            return std::unexpected(result);
        }
        return value;
    }

    export template<class T>
    [[nodiscard]] std::expected<T, error> read(std::string_view document)
    {
        constexpr glz::opts_validate options{{.null_terminated = false}};
        return read_as<T, options>(document);
    }

    export template<class T>
    [[nodiscard]] std::expected<T, error> read_legacy_object(std::span<std::byte const> bytes)
    {
        return read_as<T, legacy_options>(bytes);
    }

    export template<class T>
    [[nodiscard]] std::expected<T, error> read_legacy_object(std::wstring_view text)
    {
        if (text.contains(L'\0')) { return std::unexpected(error{.ec = error_code::syntax_error}); }
        auto bytes = utf16::to_utf8(text);
        if (!bytes) { return std::unexpected(error{.ec = error_code::unicode_escape_conversion_failure}); }
        // Glaze's streaming context rejects fields that would borrow the temporary UTF-8 buffer.
        return read_as<T, legacy_options, glz::streaming_context>(std::string_view(*bytes));
    }

    using string_map = std::map<std::wstring, std::wstring>;

    struct map_entry
    {
        std::wstring Key;
        std::wstring Value;
    };

    struct map_object
    {
        using key_type = std::wstring;
        string_map values;
        std::wstring discarded;

        auto begin() { return values.begin(); }
        auto end() { return values.end(); }

        // Glaze assigns through operator[]. Validate duplicates but keep the first value.
        std::wstring& operator[](std::wstring key)
        {
            auto [it, inserted] = values.try_emplace(std::move(key));
            return inserted ? it->second : discarded;
        }
    };

    template<glz::string_literal Name>
    struct map_envelope
    {
        std::variant<map_object, std::vector<map_entry>> field;

        struct glaze
        {
            static constexpr auto value = glz::object(Name.sv(), &map_envelope::field);
        };
    };

    export template<glz::string_literal Name>
    [[nodiscard]] std::expected<string_map, error> read_legacy_string_map(std::wstring_view text)
    {
        auto envelope = read_legacy_object<map_envelope<Name>>(text);
        if (!envelope) { return std::unexpected(envelope.error()); }
        if (auto object = std::get_if<map_object>(&envelope->field))
        {
            return std::move(object->values);
        }

        string_map values;
        for (auto& entry : std::get<std::vector<map_entry>>(envelope->field))
        {
            values.try_emplace(std::move(entry.Key), std::move(entry.Value));
        }
        return values;
    }

    export template<glz::string_literal Name>
    [[nodiscard]] std::expected<std::wstring, error> write_legacy_string_map(string_map const& values)
    {
        return write_legacy_utf16(glz::obj{Name.sv(), values});
    }
}
