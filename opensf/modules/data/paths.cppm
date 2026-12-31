module;

#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/Path.h"

export module opensf.data.paths;
import std;
import opensf.win32.errors;
import opensf.win32.records;

export namespace Common
{
    using ::Common::Directory;
    using ::Common::Path;
}

export namespace Data::Utilities
{
    inline constexpr auto FileNotFound = opensf::win32::FileNotFound;
    inline constexpr auto PathNotFound = opensf::win32::PathNotFound;
    inline constexpr auto AlreadyExists = opensf::win32::AlreadyExists;
    inline constexpr auto MaxStoragePath = opensf::win32::MaxPath;

    inline bool TryGetStoragePath(std::wstring const & name, std::wstring & value)
    {
        return Common::Environment::GetEnvironmentVariableW(name, value, Common::NOTHROW());
    }
}
