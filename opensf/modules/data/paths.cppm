module;

#include <windows.h>
#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/Path.h"

export module opensf.data.paths;

export namespace Common
{
    using ::Common::Directory;
    using ::Common::Path;
}

export namespace Data::Utilities
{
    inline constexpr auto FileNotFound = ERROR_FILE_NOT_FOUND;
    inline constexpr auto PathNotFound = ERROR_PATH_NOT_FOUND;
    inline constexpr auto AlreadyExists = ERROR_ALREADY_EXISTS;
    inline constexpr auto MaxStoragePath = MAX_PATH;

    inline bool TryGetStoragePath(std::wstring const & name, std::wstring & value)
    {
        return Common::Environment::GetEnvironmentVariableW(name, value, Common::NOTHROW());
    }
}
