import std;
import boost.ut;
import opensf.guid;

int main()
{
    using namespace boost::ut;

    "GeneratedGuidsKeepRawUuidOrder"_test = []
    {
        opensf::guid id = opensf::new_guid();
        expect(id != opensf::new_guid());
        auto bytes = std::bit_cast<std::array<std::uint8_t, 16>>(id);
        expect((bytes[6] & 0xf0) == 0x40 && (bytes[8] & 0xc0) == 0x80);
    };

    "GuidTextUsesNumericFieldOrder"_test = []
    {
        using namespace std::literals;
        constexpr opensf::guid id{0x0123abcd, 0x45ef, 0x6789, {0x80, 9, 0xab, 0xcd, 0xef, 1, 0x23, 0x45}};
        auto text = opensf::guid_text::format(id);
        expect(std::string_view(text.data(), text.size()) == "0123abcd-45ef-6789-8009-abcdef012345");
        opensf::guid parsed{};
        expect(opensf::guid_text::parse(L"0123ABCD-45EF-6789-8009-ABCDEF012345"sv, parsed));
        expect(parsed == id);
    };
}
