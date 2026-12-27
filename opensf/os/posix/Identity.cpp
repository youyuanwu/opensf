module;

#include <cerrno>
#include <pwd.h>
#include <unistd.h>

module opensf.os.identity;
import std;

namespace opensf::os
{
    std::expected<user_info, std::error_code> current_user()
    {
        std::vector<char> buffer(1024);
        passwd entry{}, * found = nullptr;
        auto uid = ::geteuid();
        int error;
        while ((error = ::getpwuid_r(uid, &entry, buffer.data(), buffer.size(), &found)) == ERANGE)
            buffer.resize(buffer.size() * 2);
        if (error) return std::unexpected(std::error_code(error, std::generic_category()));
        if (!found) return std::unexpected(std::make_error_code(std::errc::no_such_file_or_directory));
        return user_info{entry.pw_name, entry.pw_dir};
    }
}
