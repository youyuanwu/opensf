import std;
import boost.ut;
import opensf.json;
import opensf.common.json.wire;

namespace
{
    struct Record
    {
        std::int64_t sequence{};
        std::int64_t id{};

        static constexpr auto json_fields = std::tuple{
            "Sequence", Common::JsonNumberMember<&Record::sequence>{},
            "Id", Common::JsonWireMember<&Record::id>{}};
    };

    boost::ut::suite<"JsonWire"> const tests = []
    {
        using boost::ut::expect;
        using boost::ut::fatal;
        using boost::ut::operator""_test;

        "JsonWire/DirectBindingsRetainIntegerPrecision"_test = []
        {
            Record record;
            expect(!opensf::json::read_wire(record, R"({"Sequence":9007199254740993,"Id":"-9007199254740993"})")) << fatal;
            auto text = opensf::json::write_wire(record);
            expect(text && *text == LR"({"Sequence":9007199254740993,"Id":"-9007199254740993"})");
            expect(!opensf::json::read_wire(record, R"({"Sequence":"-2.5"})") && record.sequence == -2);
            expect(bool(opensf::json::read_wire(record, R"({"Sequence":9223372036854775808})")));
        };
    };
}
