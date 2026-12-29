#pragma once

#include "Common/ErrorCode.h"

namespace Data::Utilities::StorageFile
{
    bool Exists(std::wstring const & path);
    Common::ErrorCode Delete(std::wstring const & path, bool deleteReadonly = false);
    void DeleteOrThrow(std::wstring const & path);
    Common::ErrorCode Copy(std::wstring const & source, std::wstring const & destination, bool overwrite);
    Common::ErrorCode Move(std::wstring const & source, std::wstring const & destination, bool throwIfFail = true);
    Common::ErrorCode Replace(std::wstring const & replaced, std::wstring const & replacement,
                              std::wstring const & backup, bool ignoreMergeErrors);
    std::wstring PathSeparator();
}
