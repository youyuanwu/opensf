import std;
import boost.ut;
import opensf.json;

namespace json_test
{
    struct Endpoint
    {
        std::wstring Name;
        std::uint16_t Port;
        bool Enabled;
    };
}

int main()
{
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;
    using json_test::Endpoint;
    using namespace std::literals;
    namespace json = opensf::json;

    "JsonReflectsAggregateFieldsWithoutMetadata"_test = []
    {
        std::vector<Endpoint> endpoints{{L"web\U0001f30d", 8080, true}};
        auto bytes = json::write(endpoints);
        expect(bytes.has_value()) << fatal;
        expect(*bytes == "[{\"Name\":\"web\xf0\x9f\x8c\x8d\",\"Port\":8080,\"Enabled\":true}]");

        auto restored = json::read<std::vector<Endpoint>>(*bytes);
        expect(restored.has_value() && restored->size() == 1) << fatal;
        auto const& endpoint = restored->front();
        expect(endpoint.Name == endpoints.front().Name && endpoint.Port == 8080 && endpoint.Enabled);
    };

    "JsonPreservesUtf16AndEscapedControlCharacters"_test = []
    {
        auto value = json::read<std::wstring>(R"("\u4e16\u754c\u0000\ud83c\udf0d\"\\\n")");
        expect(value.has_value() && *value == L"\u4e16\u754c\0\U0001f30d\"\\\n"sv) << fatal;
        auto encoded = json::write(*value);
        expect(encoded.has_value() && encoded->contains("\\u0000")) << fatal;
        auto restored = json::read<std::wstring>(*encoded);
        expect(restored.has_value() && *restored == *value);
    };

    "JsonWritesWideMapKeysAsPropertyNames"_test = []
    {
        using Labels = std::map<std::wstring, std::wstring>;
        Labels labels{{L"region\"\u03b1", L"west"}};
        auto bytes = json::write(labels);
        expect(bytes.has_value() && *bytes == "{\"region\\\"\xce\xb1\":\"west\"}") << fatal;
        auto restored = json::read<Labels>(*bytes);
        expect(restored.has_value() && *restored == labels);
    };

    "JsonRejectsInvalidEncodings"_test = []
    {
        expect(!json::read<std::wstring>("\"\xff\"").has_value());
        expect(!json::read<std::wstring>(R"("\ud800")").has_value());
        auto invalid = json::write(Endpoint{L"\xdc00", 80, false});
        expect(!invalid.has_value() && invalid.error().ec == json::error_code::unicode_escape_conversion_failure);
    };

    "JsonReadsExactlyOneBoundedDocument"_test = []
    {
        constexpr auto input = R"({"Name":"svc"} trailing)"sv;
        auto endpoint = json::read<Endpoint>(input.substr(0, input.find(' ')));
        expect(endpoint.has_value() && endpoint->Name == L"svc" && endpoint->Port == 0);
        expect(!json::read<Endpoint>(input).has_value());
        expect(!json::read<Endpoint>(R"({"Name":"svc")").has_value());
    };

    "JsonNormalReadsRejectLegacyObjectCoercions"_test = []
    {
        expect(!json::read<Endpoint>(R"({"Unknown":1})").has_value());
        expect(!json::read<Endpoint>(R"({"Name":null})").has_value());
        expect(!json::read<Endpoint>(R"({"Name":42})").has_value());
    };

    "WireDocumentsPreserveOrderDuplicatesAndIntegerPrecision"_test = []
    {
        json::wire::value document;
        expect(json::wire::parse(document,
            R"({"z":[18446744073709551615,-9223372036854775808],"a":1,"a":"x/y"})")) << fatal;
        auto text = json::wire::stringify(document);
        expect(text && *text == LR"({"z":[18446744073709551615,-9223372036854775808],"a":1,"a":"x\/y"})");
        expect(!json::wire::parse(document, "{}{}"));
        expect(!json::wire::parse(document, R"({"nested":{"a":1})"));
        expect(!json::wire::parse(document, R"({"a":[1])"));
        expect(json::wire::parse(document, " {\"a\":true} \r\n"));
    };

    "WireStreamReadsOneCompleteDockerEventAtATime"_test = []
    {
        auto stream = R"({"value":"}{"} {"next":true}{)"sv;
        json::wire::value first, second, partial;
        expect(json::wire::parse_next(first, stream)) << fatal;
        expect(json::wire::parse_next(second, stream)) << fatal;
        expect(stream == "{");
        expect(!json::wire::parse_next(partial, stream));
        auto truncated = R"({"nested":{"a":1})"sv;
        expect(!json::wire::parse_next(partial, truncated));
    };
}
