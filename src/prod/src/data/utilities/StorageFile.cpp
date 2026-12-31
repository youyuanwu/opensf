#include "StorageFile.h"
#include "Common/File.h"
#include "Common/Path.h"

import std;

namespace Data::Utilities::StorageFile
{
    bool Exists(std::wstring const & path)
    {
        return Common::File::Exists(path);
    }

    Common::ErrorCode Delete(std::wstring const & path, bool deleteReadonly)
    {
        return Common::File::Delete2(path, deleteReadonly);
    }

    void DeleteOrThrow(std::wstring const & path)
    {
        Common::File::Delete(path, true);
    }

    Common::ErrorCode Copy(std::wstring const & source, std::wstring const & destination, bool overwrite)
    {
        return Common::File::Copy(source, destination, overwrite);
    }

    Common::ErrorCode Move(std::wstring const & source, std::wstring const & destination, bool throwIfFail)
    {
        return Common::File::Move(source, destination, throwIfFail);
    }

    Common::ErrorCode Replace(std::wstring const & replaced, std::wstring const & replacement,
                              std::wstring const & backup, bool ignoreMergeErrors)
    {
        return Common::File::Replace(replaced, replacement, backup, ignoreMergeErrors);
    }

    std::wstring PathSeparator()
    {
        return Common::Path::GetPathSeparatorWstr();
    }
}
