#pragma once

import std;
import boost.ut;
import opensf.os;

namespace opensf::tests
{
    struct file_fixture
    {
        std::filesystem::path directory = std::filesystem::temp_directory_path() /
            std::format("opensf-os-{}-{}", os::process_id(), os::timestamp());
        std::filesystem::path path = directory / "data";

        file_fixture() { boost::ut::expect(std::filesystem::create_directory(directory)) << boost::ut::fatal; }
        ~file_fixture()
        {
            std::error_code ignored;
            std::filesystem::remove(path, ignored);
            std::filesystem::remove(directory / "other", ignored);
            std::filesystem::remove(directory, ignored);
        }
    };
}
