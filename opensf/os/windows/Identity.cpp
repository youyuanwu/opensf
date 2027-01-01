module;

#include "Utf.h"
#include <lm.h>
#include <shlobj.h>

module opensf.os.identity;
import std;

namespace opensf::os
{
    namespace
    {
        using net_buffer = std::unique_ptr<std::uint8_t, decltype(&::NetApiBufferFree)>;

        std::expected<std::wstring, std::error_code> account_name(std::string const & name)
        {
            if (name.empty() || name.contains('\0'))
                return std::unexpected(std::make_error_code(std::errc::invalid_argument));
            return windows::wide(name);
        }

        std::error_code account_error(NET_API_STATUS status)
        {
            if (status == NERR_UserNotFound || status == NERR_GroupNotFound ||
                status == ERROR_NO_SUCH_ALIAS || status == ERROR_NO_SUCH_USER)
                return std::make_error_code(std::errc::no_such_file_or_directory);
            return {static_cast<int>(status), std::system_category()};
        }
    }

    std::expected<bool, std::error_code> token_membership(void * token, std::span<std::byte const> sid)
    {
        BOOL member;
        if (!::CheckTokenMembership(token, const_cast<std::byte *>(sid.data()), &member))
            return std::unexpected(windows::last_error());
        return member == TRUE;
    }

    std::expected<user_info, std::error_code> current_user()
    {
        wchar_t buffer[UNLEN + 1];
        DWORD size = UNLEN + 1;
        if (!::GetUserNameW(buffer, &size)) return std::unexpected(windows::last_error());
        auto name = windows::utf8(buffer);
        if (!name) return std::unexpected(name.error());

        PWSTR path = nullptr;
        auto hr = ::SHGetKnownFolderPath(FOLDERID_Profile, KF_FLAG_DONT_VERIFY, nullptr, &path);
        std::unique_ptr<wchar_t, decltype(&::CoTaskMemFree)> profile(path, &::CoTaskMemFree);
        if (FAILED(hr)) return std::unexpected(std::error_code(hr, std::system_category()));
        auto home = windows::utf8(profile.get());
        if (!home) return std::unexpected(home.error());
        return user_info{std::move(*name), std::move(*home)};
    }

    std::expected<std::string, std::error_code> user_comment(std::string const & user)
    {
        auto name = account_name(user);
        if (!name) return std::unexpected(name.error());
        std::uint8_t * data = nullptr;
        auto status = ::NetUserGetInfo(nullptr, name->c_str(), 1, &data);
        net_buffer buffer(data, &::NetApiBufferFree);
        if (status != NERR_Success) return std::unexpected(account_error(status));
        auto comment = reinterpret_cast<USER_INFO_1 const *>(buffer.get())->usri1_comment;
        return windows::utf8(comment ? comment : L"");
    }

    std::expected<std::vector<std::string>, std::error_code> group_members(std::string const & group)
    {
        auto name = account_name(group);
        if (!name) return std::unexpected(name.error());
        std::vector<std::string> members;
        DWORD_PTR resume = 0;
        for (;;)
        {
            std::uint8_t * data = nullptr;
            DWORD count = 0, total = 0;
            auto status = ::NetLocalGroupGetMembers(nullptr, name->c_str(), 1, &data,
                MAX_PREFERRED_LENGTH, &count, &total, &resume);
            net_buffer buffer(data, &::NetApiBufferFree);
            if (status != NERR_Success && status != ERROR_MORE_DATA)
                return std::unexpected(account_error(status));
            auto entries = reinterpret_cast<LOCALGROUP_MEMBERS_INFO_1 const *>(buffer.get());
            for (DWORD i = 0; i < count; ++i)
            {
                auto member = windows::utf8(entries[i].lgrmi1_name);
                if (!member) return std::unexpected(member.error());
                members.push_back(std::move(*member));
            }
            if (status == NERR_Success) return members;
        }
    }

    std::expected<std::vector<std::string>, std::error_code> user_groups(std::string const & user)
    {
        auto name = account_name(user);
        if (!name) return std::unexpected(name.error());
        std::uint8_t * data = nullptr;
        DWORD count = 0, total = 0;
        auto status = ::NetUserGetLocalGroups(nullptr, name->c_str(), 0, LG_INCLUDE_INDIRECT,
            &data, MAX_PREFERRED_LENGTH, &count, &total);
        net_buffer buffer(data, &::NetApiBufferFree);
        if (status != NERR_Success) return std::unexpected(account_error(status));
        auto entries = reinterpret_cast<LOCALGROUP_USERS_INFO_0 const *>(buffer.get());
        std::vector<std::string> groups;
        groups.reserve(count);
        for (DWORD i = 0; i < count; ++i)
        {
            auto group = windows::utf8(entries[i].lgrui0_name);
            if (!group) return std::unexpected(group.error());
            groups.push_back(std::move(*group));
        }
        return groups;
    }
}
