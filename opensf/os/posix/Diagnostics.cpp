module;

#include <execinfo.h>
#include <grp.h>
#include <pwd.h>
#include <reproc++/run.hpp>
#include <unistd.h>
#if defined(__linux__)
#include <sys/fsuid.h>
#endif

module opensf.os.diagnostics;
import std;

namespace opensf::os
{
    std::string file_access_diagnostics(std::filesystem::path const & path)
    {
#if defined(__linux__)
        auto uid = static_cast<uid_t>(::setfsuid(-1));
        auto gid = static_cast<gid_t>(::setfsgid(-1));
#else
        auto uid = ::geteuid();
        auto gid = ::getegid();
#endif
        std::array<char, 16384> storage;
        auto groupName = [&](gid_t id) {
            group entry{}, * found = nullptr;
            if (::getgrgid_r(id, &entry, storage.data(), storage.size(), &found) == 0 && found)
            {
                return std::format("{}/{}", id, entry.gr_name);
            }
            return std::to_string(id);
        };
        auto text = std::format("fsuid={}", uid);
        passwd entry{}, * found = nullptr;
        if (::getpwuid_r(uid, &entry, storage.data(), storage.size(), &found) == 0 && found)
        {
            text += std::format("/{}", entry.pw_name);
        }
        text += std::format(",fsgid={}", groupName(gid));
        if (auto count = ::getgroups(0, nullptr); count > 0)
        {
            std::vector<gid_t> groups(count);
            count = ::getgroups(count, groups.data());
            if (count > 0)
            {
                text += ",groups={" + groupName(groups[0]);
                for (int i = 1; i < count; ++i) { text += "," + groupName(groups[i]); }
                text += "}";
            }
        }
        std::string acl;
        std::array<std::string, 3> arguments{"getfacl", "--", path.string()};
        auto [status, error] = reproc::run(arguments, {}, reproc::sink::string(acl), reproc::sink::null);
        if (!error && status == 0 && !acl.empty())
        {
            if (acl.back() == '\n') { acl.pop_back(); }
            std::ranges::replace(acl, '\n', ',');
            text += ",facl={" + acl + "}";
        }
        return text;
    }

    std::span<void *> capture_stack(std::span<void *> buffer, std::size_t skip) noexcept
    {
        if (buffer.empty()) return {};
        auto capacity = static_cast<int>(std::min<std::size_t>(buffer.size(), std::numeric_limits<int>::max()));
        auto count = ::backtrace(buffer.data(), capacity);
        if (count <= 0) return {};
        if (!buffer[count - 1]) --count;
        if (skip >= static_cast<std::size_t>(count)) return {};
        return buffer.first(count).subspan(skip + 1);
    }

    stack_symbols::stack_symbols(std::span<void * const> frames) noexcept
    {
        if (frames.empty() || !std::in_range<int>(frames.size())) return;
        names_.reset(::backtrace_symbols(frames.data(), static_cast<int>(frames.size())));
        count_ = frames.size();
    }
}
