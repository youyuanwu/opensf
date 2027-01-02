module;

#include <glaze/json/read.hpp>
#include <glaze/json/write.hpp>
#include <opensf/utf16.h>

export module opensf.json;
import std;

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
        std::string bytes;
        glz::parse<glz::JSON>::op<Options>(bytes, context, it, end);
        if (glz::parse_failed(context.error)) { return; }

        auto text = opensf::utf16::from_utf8(bytes);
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

    export template<class T>
    [[nodiscard]] std::expected<T, error> read(std::string_view document)
    {
        constexpr glz::opts_validate options{{.null_terminated = false}};
        T value{};
        if (auto result = glz::read<options>(value, document))
        {
            return std::unexpected(result);
        }
        return value;
    }
}
