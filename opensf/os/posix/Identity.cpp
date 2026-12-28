module;

#include <cerrno>
#include <grp.h>
#include <pwd.h>
#include <unistd.h>

module opensf.os.identity;
import std;

namespace opensf::os
{
    std::expected<bool, std::error_code> token_membership(void *, std::span<std::uint8_t const>)
    {
        return std::unexpected(std::make_error_code(std::errc::operation_not_supported));
    }

    namespace
    {
        // Copy the requested fields while the reentrant lookup's storage is alive.
        template<class Entry, class Lookup, class Key, class Read>
        auto lookup(Lookup fn, Key key, Read read)
            -> std::expected<std::invoke_result_t<Read, Entry const &>, std::error_code>
        {
            std::vector<char> buffer(1024);
            Entry entry{}, * found = nullptr;
            int error;
            while ((error = fn(key, &entry, buffer.data(), buffer.size(), &found)) == ERANGE)
                buffer.resize(buffer.size() * 2);
            if (error) return std::unexpected(std::error_code(error, std::generic_category()));
            if (!found) return std::unexpected(std::make_error_code(std::errc::no_such_file_or_directory));
            return read(*found);
        }

        bool invalid_name(std::string const & name)
        {
            return name.empty() || name.contains('\0');
        }
    }

    std::expected<user_info, std::error_code> current_user()
    {
        return lookup<passwd>(::getpwuid_r, ::geteuid(), [](passwd const & user) {
            return user_info{user.pw_name, user.pw_dir};
        });
    }

    std::expected<std::string, std::error_code> user_comment(std::string const & name)
    {
        if (invalid_name(name)) return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        return lookup<passwd>(::getpwnam_r, name.c_str(), [](passwd const & user) {
            return std::string(user.pw_gecos ? user.pw_gecos : "");
        });
    }

    std::expected<std::vector<std::string>, std::error_code> group_members(std::string const & name)
    {
        if (invalid_name(name)) return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        return lookup<group>(::getgrnam_r, name.c_str(), [](group const & entry) {
            std::vector<std::string> members;
            for (auto member = entry.gr_mem; member && *member; ++member)
                members.emplace_back(*member);
            return members;
        });
    }

    std::expected<std::vector<std::string>, std::error_code> user_groups(std::string const & name)
    {
        if (invalid_name(name)) return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        auto primary = lookup<passwd>(::getpwnam_r, name.c_str(), [](passwd const & user) {
            return user.pw_gid;
        });
        if (!primary) return std::unexpected(primary.error());

#if defined(__APPLE__)
        using group_id = int;
#else
        using group_id = gid_t;
#endif
        int count = 16;
        std::vector<group_id> ids(count);
        while (::getgrouplist(name.c_str(), *primary, ids.data(), &count) < 0)
        {
            if (count <= static_cast<int>(ids.size()))
                return std::unexpected(std::make_error_code(std::errc::io_error));
            ids.resize(count);
        }

        std::vector<std::string> groups;
        groups.reserve(count);
        for (int i = 0; i < count; ++i)
        {
            auto result = lookup<group>(::getgrgid_r, ids[i], [](group const & entry) {
                return std::string(entry.gr_name);
            });
            if (!result) return std::unexpected(result.error());
            groups.push_back(std::move(*result));
        }
        return groups;
    }
}
