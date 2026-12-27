module;

#include "Utf.h"
#include <lmcons.h>
#include <shlobj.h>

module opensf.os.identity;
import std;

namespace opensf::os
{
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
}
