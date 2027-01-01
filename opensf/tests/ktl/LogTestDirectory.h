#pragma once

#include <ktl.h>
#include <opensf/detail/guid_text.h>

import std;

class LogTestDirectory
{
public:
    LogTestDirectory()
    {
        KGuid id;
        id.CreateNew();
        auto name = opensf::guid_text::format(id);
        directory = std::filesystem::absolute("ktl-log-" + std::string(name.begin(), name.end()));
        KInvariant(std::filesystem::create_directory(directory));
    }

    LogTestDirectory(LogTestDirectory const&) = delete;
    LogTestDirectory& operator=(LogTestDirectory const&) = delete;

    ~LogTestDirectory()
    {
        std::error_code ignored;
        std::filesystem::remove_all(directory, ignored);
    }

    std::filesystem::path file(std::filesystem::path const& name) const
    {
        return directory / name;
    }

    std::wstring path(std::filesystem::path const& name) const
    {
        auto units = file(name).u16string();
        return {units.begin(), units.end()};
    }

private:
    std::filesystem::path directory;
};
