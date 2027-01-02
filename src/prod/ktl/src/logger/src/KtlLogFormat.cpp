/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    KtlLogFormat.cpp

    Description:
      Physical log path construction and validation.

    History:
      PengLi, Richhas    12-Mar-2011         Initial version.

--*/

module opensf.ktl.physical_log.format;
import std;
import opensf.os.file;

extern "C++" std::wstring ktl::log::default_path(const opensf::guid& id)
{
    auto text = opensf::guid_text::format<opensf::guid_text::layout::braced>(id);
    std::wstring path(&RvdDiskLogConstants::DirectoryName());
    path.append(&RvdDiskLogConstants::NamePrefix()).append(text.begin(), text.end());
    path += &RvdDiskLogConstants::NameExtension();
    return path;
}

namespace
{
    bool equal_ascii(std::wstring_view left, std::wstring_view right)
    {
        auto lower = [](wchar_t c) { return c >= L'A' && c <= L'Z' ? c + 32 : c; };
        return std::ranges::equal(left, right, std::equal_to{}, lower, lower);
    }
}

bool RvdDiskLogConstants::IsValidLogFileName(std::wstring_view name, KGuid& id)
{
    id.SetToNull();
    if (name.size() != LogFileNameLength || !equal_ascii(name.substr(0, NamePrefixSize), &NamePrefix()) ||
        !equal_ascii(name.substr(LogFileNameExtensionOffset), &NameExtension())) { return false; }
    auto text = name.substr(LogFileNameGuidOffset, LogFileNameGuidStrLength);
    return text.front() == L'{' && text.back() == L'}' &&
        opensf::guid_text::parse(text.substr(1, text.size() - 2), id);
}

ktl::StatusCode RvdDiskLogConstants::ValidatePath(std::wstring_view path)
{
    auto separator = opensf::os::native_path_syntax.first_separator(path);
    if (separator == path.npos) { return ktl::status::invalid_parameter; }
    auto start = separator + 1;
    auto end = opensf::os::native_path_syntax.next_separator(path, start);
    if (end != path.npos && equal_ascii(path.substr(start, end - start), &RawDirectoryNameStr()))
    {
        return ktl::status::access_denied;
    }
    return ktl::status::success;
}
