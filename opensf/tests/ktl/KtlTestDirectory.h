#pragma once

import std;
import opensf.ktl.types;

class KtlTestDirectory
{
public:
    KtlTestDirectory()
    {
        KGuid id;
        id.CreateNew();
        auto name = opensf::guid_text::format(id);
        directory = std::filesystem::absolute("ktl-test-" + std::string(name.begin(), name.end()));
        if (!std::filesystem::create_directory(directory))
        {
            throw std::runtime_error("KTL test directory already exists");
        }
    }

    KtlTestDirectory(KtlTestDirectory const&) = delete;
    KtlTestDirectory& operator=(KtlTestDirectory const&) = delete;

    ~KtlTestDirectory()
    {
        std::error_code ignored;
        std::filesystem::remove_all(directory, ignored);
    }

    std::filesystem::path file(std::filesystem::path const& name) const
    {
        return directory / name;
    }

    std::wstring path(std::filesystem::path const& name = {}) const
    {
        auto units = (name.empty() ? directory : file(name)).u16string();
        return {units.begin(), units.end()};
    }

private:
    std::filesystem::path directory;
};
