#include <opensf/utf16.h>

import std;
import boost.ut;

namespace utf16 = opensf::utf16;

int main()
{
    using namespace boost::ut;
    using namespace std::literals;

    "Utf16PreservesNullsAndSurrogatePairs"_test = []
    {
        constexpr auto bytes = "A\0\xf0\x9f\x8c\x8d"sv;
        auto text = utf16::from_utf8(bytes);
        expect(text.has_value() && *text == L"A\0\U0001f30d"sv);
        if (text)
        {
            expect(utf16::is_valid(*text));
            auto encoded = utf16::to_utf8(*text);
            expect(encoded.has_value() && *encoded == bytes);
        }
    };

    "BoundedDecodeNeverWritesHalfAPair"_test = []
    {
        utf16::code_unit buffer[] = {L'?', L'!', L'#'};
        auto shortBuffer = utf16::decode("A\xf0\x9f\x8c\x8d", {buffer, 2});
        expect(!shortBuffer.has_value() && shortBuffer.error() == std::errc::no_buffer_space);
        expect(buffer[0] == L'A' && buffer[1] == L'!' && buffer[2] == L'#');
        auto full = utf16::decode("A\xf0\x9f\x8c\x8d", buffer);
        expect(full.has_value() && *full == 3 && utf16::view(buffer, 3) == L"A\U0001f30d");
    };

    "MalformedSequencesReturnEncodingErrors"_test = []
    {
        auto truncated = utf16::from_utf8("\xf0\x9f");
        expect(!truncated.has_value() && truncated.error() == std::errc::illegal_byte_sequence);
        auto surrogate = utf16::to_utf8(L"\xdc00");
        expect(!surrogate.has_value() && surrogate.error() == std::errc::illegal_byte_sequence);
        expect(!utf16::is_valid(L"\xdc00") && !utf16::is_valid(L"file\xd800") && !utf16::is_valid(L"\xd800/"));
    };
}
