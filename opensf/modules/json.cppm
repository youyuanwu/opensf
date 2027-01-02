module;

#include <glaze/json/read.hpp>
#include <glaze/json/write.hpp>
#include <glaze/json/generic.hpp>
#include <opensf/utf16.h>

// Glaze-based JSON reading and writing with UTF-16 support.
export module opensf.json;
import std;

namespace opensf::json
{
    struct write_options : glz::opts
    {
        bool escape_control_characters = true;
    };

    struct wire_write_options : write_options {};

    struct wire_write_context : glz::context
    {
        unsigned flags{};
    };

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

// Binary SF models are not aggregates. Let them bind existing members without
// including Glaze headers in every component that consumes their declarations.
template<class T> requires requires { T::json_fields; }
struct glz::meta<T>
{
    static constexpr auto value = std::apply([](auto... fields) { return glz::object(fields...); }, T::json_fields);
    static constexpr bool custom_read = requires(T& model) { model.json_input(); };

    static constexpr bool conditional = std::apply([](auto... fields) {
        return (requires { fields.include; } || ...);
    }, T::json_fields);

    static bool skip_if(auto const& field, std::string_view key, glz::meta_context)
        requires (conditional || requires { T::json_skip(key); })
    {
        if constexpr (requires { field.skip; }) { if (field.skip) { return true; } }
        if constexpr (requires { T::json_skip(key); }) { return T::json_skip(key); }
        return false;
    }
};

template<class T> requires requires(T& model) { model.json_input(); }
struct glz::from<glz::JSON, T>
{
    template<auto Options>
    static void op(T& model, auto& context, auto& it, auto end)
    {
        auto input = model.json_input();
        glz::parse<glz::JSON>::op<Options>(input, context, it, end);
        if (!glz::parse_failed(context.error)) { input.apply(); }
    }
};

// A member getter can opt into a wire representation without changing the
// model's storage or changing how unrelated Glaze users encode the same type.
export namespace opensf::json::wire
{
    using glz::string_literal;

    template<auto Getter, class T>
    struct output
    {
        T const& model;
    };

    template<class Codec, class T>
    struct converted
    {
        T& field;
        bool skip = false;
    };
}

template<auto Getter, class T>
struct glz::from<glz::JSON, opensf::json::wire::output<Getter, T>> : glz::from<glz::JSON, glz::skip> {};

template<auto Getter, class T>
struct glz::to<glz::JSON, opensf::json::wire::output<Getter, T>>
{
    template<auto Options>
    static void op(auto const& member, auto& context, auto& buffer, auto& index)
    {
        glz::serialize<glz::JSON>::op<Options>(Getter(member.model), context, buffer, index);
    }
};

template<class Codec, class T>
struct glz::from<glz::JSON, opensf::json::wire::converted<Codec, T>>
{
    template<auto Options>
    static void op(auto&& member, auto& context, auto& it, auto end)
    {
        if (member.skip) { glz::skip_value<glz::JSON>::op<Options>(context, it, end); return; }
        if constexpr (std::is_void_v<Codec>)
        {
            glz::parse<glz::JSON>::op<Options>(member.field, context, it, end);
        }
        else
        {
            typename Codec::Input input{};
            glz::parse<glz::JSON>::op<Options>(input, context, it, end);
            if (glz::parse_failed(context.error)) { return; }
            if (!Codec::Read(std::move(input), member.field)) { context.error = glz::error_code::syntax_error; }
        }
    }
};

template<class Codec, class T>
struct glz::to<glz::JSON, opensf::json::wire::converted<Codec, T>>
{
    template<auto Options>
    static void op(auto const& member, auto& context, auto& buffer, auto& index)
    {
        if constexpr (std::is_void_v<Codec>)
        {
            glz::serialize<glz::JSON>::op<Options>(member.field, context, buffer, index);
        }
        else if constexpr (requires { Codec::Write(member.field, 0u); })
        {
            unsigned flags{};
            if constexpr (requires { context.flags; }) { flags = context.flags; }
            auto output = Codec::Write(member.field, flags);
            if (!output) { context.error = glz::error_code::syntax_error; return; }
            glz::serialize<glz::JSON>::op<Options>(*output, context, buffer, index);
        }
        else
        {
            glz::serialize<glz::JSON>::op<Options>(Codec::Write(member.field), context, buffer, index);
        }
    }
};

template<class T> requires (T::json_omit_empty || requires (std::string_view key) { T::json_key(key); })
struct glz::meta<T>
{
    static constexpr bool skip_if(auto const& field, std::string_view, glz::meta_context)
        requires (T::json_omit_empty)
    {
        if constexpr (requires { field.empty(); }) { return field.empty(); }
        return false;
    }

    static constexpr std::string_view rename_key(std::string_view key)
        requires requires { T::json_key(key); }
    {
        return T::json_key(key);
    }
};

template<>
struct glz::from<glz::JSON, std::wstring>
{
    template<auto Options>
    static void op(std::wstring& value, auto& context, auto& it, auto end)
    {
        constexpr bool legacy = std::derived_from<decltype(Options), opensf::json::legacy_object_options>;
        // SF also accepts numbers for wide string fields.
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

        // Legacy SF strings stop at the first embedded null.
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
        std::wstring_view input = value;
        if constexpr (std::derived_from<decltype(Options), opensf::json::wire_write_options>)
        {
            input = input.substr(0, input.find(L'\0'));
        }
        auto bytes = opensf::utf16::to_utf8(input);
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

    export template<class T>
    [[nodiscard]] std::expected<std::wstring, error> write_wire(T const& value, unsigned flags = 0)
    {
        std::string bytes;
        wire_write_context context{};
        context.flags = flags;
        if (auto result = glz::write<wire_write_options{}>(value, bytes, context)) { return std::unexpected(result); }
        return legacy_text(bytes);
    }

    // SF contracts can choose keys at runtime, inherit fields and activate a
    // subtype from Kind. Keep their field order and duplicate keys until the
    // receiving model decides how to merge them.
    namespace wire
    {
        export template<class T>
        struct members
        {
            using key_type = std::string;
            using mapped_type = T;
            using value_type = std::pair<std::string, T>;
            std::vector<value_type> entries;

            auto begin() const { return entries.begin(); }
            auto end() const { return entries.end(); }
            auto begin() { return entries.begin(); }
            auto end() { return entries.end(); }
            bool empty() const { return entries.empty(); }
            auto size() const { return entries.size(); }
            auto find(std::string_view key) const { return std::ranges::find(entries, key, &value_type::first); }
            auto find(std::string_view key) { return std::ranges::find(entries, key, &value_type::first); }
            void insert(value_type entry) { entries.push_back(std::move(entry)); }
            T& operator[](std::string key) { return entries.emplace_back(std::move(key), T{}).second; }
        };

        export using value = glz::generic_json<glz::num_mode::u64, members>;

        export auto to_utf8(std::wstring_view text) { return utf16::to_utf8(text); }
        export auto from_utf8(std::string_view bytes) { return utf16::from_utf8(bytes); }

        export bool parse_next(value& result, std::string_view& bytes)
        {
            // A bounded generic_json read can report success at EOF inside a
            // nested value. Glaze's validating skip checks every closing delimiter.
            constexpr glz::opts_validate options{{.null_terminated = false}, true, false};
            glz::skip boundary;
            auto status = glz::read<options>(boundary, bytes);
            if (status || !status.count) { return false; }
            value parsed;
            if (glz::read<options>(parsed, bytes.substr(0, status.count))) { return false; }
            result = std::move(parsed);
            bytes.remove_prefix(status.count);
            return true;
        }

        export bool parse(value& result, std::string_view bytes)
        {
            return parse_next(result, bytes) && bytes.find_first_not_of(" \t\r\n") == std::string_view::npos;
        }

        export auto stringify(value const& document) { return write_legacy_utf16(document); }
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

    struct wire_options : legacy_object_options
    {
        bool validate_trailing_whitespace = true;
        bool append_arrays = true;
    };

    export template<class T>
    [[nodiscard]] error read_wire(T& value, std::string_view bytes)
    {
        constexpr wire_options options{legacy_options};
        glz::skip boundary;
        if (auto result = glz::read<options>(boundary, bytes)) { return result; }
        glz::streaming_context context{};
        return glz::read<options>(value, bytes, context);
    }

    template<class T, auto Options>
    std::expected<T, error> read_utf16(std::wstring_view text)
    {
        if (text.contains(L'\0')) { return std::unexpected(error{.ec = error_code::syntax_error}); }
        auto bytes = utf16::to_utf8(text);
        if (!bytes) { return std::unexpected(error{.ec = error_code::unicode_escape_conversion_failure}); }
        // Glaze's streaming context rejects fields that would borrow the temporary UTF-8 buffer.
        if constexpr (std::derived_from<decltype(Options), wire_options>)
        {
            T value{};
            if (auto result = read_wire(value, std::string_view(*bytes))) { return std::unexpected(result); }
            return value;
        }
        else
        {
            return read_as<T, Options, glz::streaming_context>(std::string_view(*bytes));
        }
    }

    export template<class T>
    [[nodiscard]] std::expected<T, error> read_legacy_object(std::wstring_view text)
    {
        return read_utf16<T, legacy_options>(text);
    }

    // Transport payloads require one complete document, unlike legacy config files.
    export template<class T>
    [[nodiscard]] std::expected<T, error> read_wire(std::wstring_view text)
    {
        return read_utf16<T, wire_options{legacy_options}>(text);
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

    template<glz::string_literal Name, auto Options>
    std::expected<string_map, error> read_map(std::wstring_view text)
    {
        auto envelope = read_utf16<map_envelope<Name>, Options>(text);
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
    [[nodiscard]] std::expected<string_map, error> read_legacy_string_map(std::wstring_view text)
    {
        return read_map<Name, legacy_options>(text);
    }

    export template<glz::string_literal Name>
    [[nodiscard]] std::expected<string_map, error> read_wire_string_map(std::wstring_view text)
    {
        return read_map<Name, wire_options{legacy_options}>(text);
    }

    export template<glz::string_literal Name>
    [[nodiscard]] std::expected<std::wstring, error> write_legacy_string_map(string_map const& values)
    {
        return write_legacy_utf16(glz::obj{Name.sv(), values});
    }
}
