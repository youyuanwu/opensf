import std;
import boost.ut;
import opensf.common.json.legacy;

namespace
{
    struct Message : Common::IFabricJsonSerializable
    {
        std::wstring name;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"Name", name);
        }
    };

    boost::ut::suite<"JsonLegacy"> const tests = []
    {
        using boost::ut::expect;
        using boost::ut::fatal;
        using boost::ut::operator""_test;

        "JsonLegacy/VirtualBodyUsesCompatibilityModule"_test = []
        {
            Message message;
            Common::IFabricJsonSerializable & body = message;
            constexpr auto flags = Common::JsonSerializerFlags::Default;
            expect(opensf::json::legacy::read(body, R"({"Name":"a/b","Name":null})", flags)) << fatal;
            auto text = opensf::json::legacy::write(body, flags);
            expect(text && *text == LR"({"Name":"a\/b"})");
        };
    };
}
