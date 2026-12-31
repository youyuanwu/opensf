#pragma once

import std;
import opensf.os.async_file;

namespace ktl
{
    struct AsyncFileBinding
    {
        opensf::os::async_file file;
        int descriptor; // Borrowed from file for synchronous KXM flushes.

        static opensf::os::async_file_service& Service();
        static std::expected<AsyncFileBinding, std::error_code> Bind(int fd);
    };
}
