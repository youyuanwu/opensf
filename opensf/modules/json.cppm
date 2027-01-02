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
}

// Treat wide map keys as JSON strings rather than quoting serialized JSON.
template<>
struct glz::meta<std::wstring>
{
    using mimic = std::string;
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

    template<class T, auto Options>
    std::expected<T, error> read_as(auto document)
    {
        T value{};
        if (auto result = glz::read<Options>(value, document))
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
        constexpr legacy_object_options options{{.null_terminated = false, .error_on_unknown_keys = false}};
        return read_as<T, options>(bytes);
    }
}
