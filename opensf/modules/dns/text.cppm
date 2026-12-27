export module opensf.dns.text;
import std;

export namespace opensf::dns
{
    std::optional<std::string> to_utf8(std::wstring_view text, std::size_t max_bytes);
    std::optional<std::wstring> from_utf8(std::string_view text);
}
