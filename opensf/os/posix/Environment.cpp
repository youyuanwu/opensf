module;

#include <cerrno>
#include <cstdlib>
#include <unistd.h>
#if defined(__APPLE__)
#include <crt_externs.h>
#endif

module opensf.os.environment;
import std;

namespace opensf::os
{
    std::error_code detail::write_variable(std::string const & name, std::string const * value)
    {
        int rc = value ? ::setenv(name.c_str(), value->c_str(), 1) : ::unsetenv(name.c_str());
        if (rc != 0) return {errno, std::generic_category()};
        return {};
    }

    std::expected<std::string, std::error_code> detail::read_variable(std::string const & name)
    {
        if (auto value = std::getenv(name.c_str())) return std::string(value);
        return std::unexpected(std::make_error_code(std::errc::no_such_file_or_directory));
    }

    std::expected<environment_map, std::error_code> detail::read_environment()
    {
        environment_map result;
#if defined(__APPLE__)
        auto entries = *_NSGetEnviron();
#else
        auto entries = ::environ;
#endif
        for (auto entry = entries; entry && *entry; ++entry)
        {
            std::string_view item(*entry);
            auto equal = item.find('=');
            if (equal != 0 && equal != item.npos)
                result.emplace(item.substr(0, equal), item.substr(equal + 1));
        }
        return result;
    }

    char path_list_separator() noexcept { return ':'; }

    std::expected<std::string, std::error_code> expand_environment(std::string const & text)
    {
        // SF on Unix drops missing variables and treats an unmatched '%' as a literal suffix.
        std::string expanded;
        std::size_t pos = 0;
        for (;;)
        {
            auto begin = text.find('%', pos);
            expanded.append(text, pos, begin - pos);
            if (begin == text.npos) break;
            auto end = text.find('%', begin + 1);
            if (end == text.npos)
            {
                expanded.append(text, begin + 1);
                break;
            }
            if (auto value = getenv(text.substr(begin + 1, end - begin - 1))) expanded += *value;
            pos = end + 1;
        }
        return expanded;
    }
}
