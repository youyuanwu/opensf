// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Path.h"
#include "Common/AssertWF.h"
#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/File.h"
#include "Common/FileAdapters.h"
#include "Common/Global.h"

import std;
import opensf.common.strings;
import opensf.os.file;

namespace
{
    namespace fs = std::filesystem;
    constexpr char Separator = fs::path::preferred_separator;

    using Common::FileAdapters::PathFromUtf16;
    using Common::FileAdapters::SfPath;

    void CheckInvalidPathChars(std::string const & path)
    {
        std::size_t index = path.find_first_of("\"<>|");
        ASSERT_IF(index != std::string::npos, "Path contains invalid characters");
    }

    void CheckInvalidPathChars(std::wstring const & path)
    {
        std::size_t index = path.find_first_of(L"\"<>|");
        ASSERT_IF(index != std::wstring::npos, "Path contains invalid characters");
    }

    template <typename StringType>
    struct PathT
    {
        // SF filenames recognize drive delimiters and Windows separators even on Linux.
        using Char = typename StringType::value_type;
        static constexpr Char FileSeparators[] = { '/', '\\', ':' };
        static constexpr Char DirectorySeparators[] = { '/', '\\' };

        static std::size_t ExtensionIndex(StringType const & path)
        {
            auto dot = path.rfind('.');
            if (dot == StringType::npos || path.find_first_of(FileSeparators, dot, std::size(FileSeparators)) != StringType::npos)
            {
                return StringType::npos;
            }
            return dot;
        }

        // Changes the extension of a file path. The path parameter
        // specifies a file path, and the extension parameter
        // specifies a file extension (with a leading period, such as
        // ".exe" or ".cs").
        //
        // The function returns a file path with the same root, directory, and base
        // name parts as path, but with the file extension changed to
        // the specified extension. If path is null, the function
        // returns null. If path does not contain a file extension,
        // the new file extension is appended to the path. If extension
        // is null, any exsiting extension is removed from path.
        static void ChangeExtension(StringType & path, StringType const & extension)
        {
            CheckInvalidPathChars(path);

            auto index = ExtensionIndex(path);
            if (index != StringType::npos)
            {
                path.resize(index);
            }

            if (!extension.empty() && extension[0] != '.')
            {
                path.push_back('.');
            }

            path.append(extension);
        }

        static void EscapePath(StringType & path)
        {
            if (!path.empty())
            {
                path.insert(0, 1, '"');
                path.push_back('"');
            }
        }

        static void CombineInPlace(StringType & path1, StringType const & path2, bool escapePath)
        {
            if (!path2.empty() && !path1.empty() && path1.back() != Separator)
            {
                path1.push_back(Separator);
            }

            path1.append(path2);

            if (escapePath)
            {
                EscapePath(path1);
            }
        }

        static StringType Combine(StringType const & path1, StringType const & path2, bool escapePath)
        {
            StringType result (path1);
            CombineInPlace(result, path2, escapePath);
            return result;
        }

        // Returns the directory path of a file path. This method effectively
        // removes the last element of the given file path, i.e. it returns a
        // string consisting of all characters up to but not including the last
        // backslash ("\") in the file path. The returned value is null if the file
        // path is null or if the file path denotes a root (such as "\", "C:", or
        // "\\server\share").
        static StringType GetDirectoryName(StringType const & path)
        {
            CheckInvalidPathChars(path);
            auto index = path.find_last_of(DirectorySeparators, StringType::npos, std::size(DirectorySeparators));
            if (index == StringType::npos || index == 0 || index < GetRootLength(path)) { return {}; }
            return path.substr(0, index);
        }

        static std::size_t GetRootLength(StringType const & path)
        {
            if (path.size() >= 2 && path[1] == ':') { return 2; }
            if (!path.starts_with(Separator)) { return 0; }
            if (path.size() == 1 || path[1] != Separator) { return 1; }
            auto end = path.find(Separator, 2);
            return end == StringType::npos ? path.size() : end;
        }

        static StringType GetFileNameWithoutExtension(StringType const & path)
        {
            StringType result = GetFileName(path);
            std::size_t index = result.rfind('.');

            if (index == StringType::npos)
                return result;

            result.resize(index);
            return result;
        }

        static StringType GetFileName(StringType const & path)
        {
            auto index = path.find_last_of(FileSeparators, StringType::npos, std::size(FileSeparators));
            return index == StringType::npos ? path : path.substr(index + 1);
        }
    };
}

namespace Common
{
    Common::GlobalWString const Path::SfpkgExtension = make_global<std::wstring>(L".sfpkg");

    bool IsValidDriveChar(wchar_t value)
    {
        return ((value >= L'A' && value <= L'Z') || (value >= L'a' && value <= L'z'));
    }

    std::wstring NormalizeDirectorySeparators(std::wstring_view path)
    {
        auto first = path.find_first_not_of(L' ');
        if (first != std::wstring_view::npos &&
            (path[first] == Separator ||
             (first + 1 < path.size() && path[first + 1] == L':' && IsValidDriveChar(path[first]))))
        {
            path.remove_prefix(first);
        }

        std::wstring result;
        result.reserve(path.size());
        // Keep the first separator separately so a leading UNC pair survives.
        if (path.starts_with(Separator))
        {
            result.push_back(Separator);
            path.remove_prefix(1);
        }
        for (std::size_t i = 0; i < path.size(); ++i)
        {
            if (path[i] == Separator && (i + 1 == path.size() || path[i + 1] == Separator))
            {
                continue;
            }
            result.push_back(path[i]);
        }
        return result;
    }

    void Path::ChangeExtension(std::string & path, std::string const & extension)
    {
        PathT<std::string>::ChangeExtension(path, extension);
    }

    void Path::ChangeExtension(std::wstring & path, std::wstring const & extension)
    {
        PathT<std::wstring>::ChangeExtension(path, extension);
    }

    std::string Path::GetDirectoryName(std::string const & path)
    {
        return PathT<std::string>::GetDirectoryName(path);
    }

    std::wstring Path::GetDirectoryName(std::wstring const & path)
    {
        return PathT<std::wstring>::GetDirectoryName(path);
    }

    // Returns the parent directory path n levels deep, based on "level". 
    // Wraps GetDirectoryName.

    std::wstring Path::GetParentDirectory(std::wstring const & directory, int level)
    {
        std::wstring parentDirectory = directory;
        for (int i = 0; i < level; ++i)
        {
            parentDirectory = Path::GetDirectoryName(parentDirectory);
        }

        return parentDirectory;
    }

    // Returns the extension of the given path. The returned value includes the
    // period (".") character of the extension 
    std::wstring Path::GetExtension(std::wstring const & path)
    {
        CheckInvalidPathChars(path);

        auto index = PathT<std::wstring>::ExtensionIndex(path);
        if (index == std::wstring::npos)
            return L"";

        return path.substr(index);
    }

    // Returns the name and extension parts of the given path. The resulting
    // string contains the characters of path that follow the last
    // backslash ("\"), slash ("/"), or colon (":") character in 
    // path. The resulting string is the entire path if path 
    // contains no backslash after removing trailing slashes, slash, or colon characters. The resulting 
    // string is null if path is null.

    std::wstring Path::GetFileName(std::wstring const & path)
    {
       return PathT<std::wstring>::GetFileName(path);
    }

    std::string Path::GetFileName(std::string const & path)
    {
        return PathT<std::string>::GetFileName(path);
    }

    std::wstring Path::GetFileNameWithoutExtension(std::wstring const & path)
    {
        return PathT<std::wstring>::GetFileNameWithoutExtension(path);
    }

    std::string Path::GetFileNameWithoutExtension(std::string const & path)
    {
        return PathT<std::string>::GetFileNameWithoutExtension(path);
    }

    bool Path::IsSfpkg(std::wstring const & path)
    {
        std::wstring extension = Path::GetExtension(path);
        return StringUtility::AreEqualCaseInsensitive(extension, *SfpkgExtension);
    }

    void Path::AddSfpkgExtension(/* [in][out] */ std::wstring & path)
    {
        Path::ChangeExtension(path, *SfpkgExtension);
    }

    // Returns the root portion of the given path. The resulting string
    // consists of those rightmost characters of the path that constitute the
    // root of the path. Possible patterns for the resulting string are: An
    // empty string (a relative path on the current drive), "\" (an absolute
    // path on the current drive), "X:" (a relative path on a given drive,
    // where X is the drive letter), "X:\" (an absolute path on a given drive),
    // and "\\server\share" (a UNC path for a given server and share name).
    // The resulting string is null if path is null.
    std::wstring Path::GetPathRoot(std::wstring const & path)
    {
        CheckInvalidPathChars(path);

        std::wstring normalizedPath = NormalizeDirectorySeparators(path);

        std::size_t pathRoot = PathT<std::wstring>::GetRootLength(normalizedPath);

        return pathRoot == 0 ? L"" : normalizedPath.substr(0, pathRoot);
    }

    std::wstring Path::NormalizePathSeparators(std::wstring const & path)
    {
        return NormalizeDirectorySeparators(path);
    }

    std::wstring Path::GetFullPath(std::wstring const & path)
    {
        CheckInvalidPathChars(path);
        auto full = NormalizeDirectorySeparators(path);
        auto rootLength = PathT<std::wstring>::GetRootLength(full);
        if (rootLength == 0)
        {
            full = Combine(Directory::GetCurrentDirectory(), full);
            rootLength = PathT<std::wstring>::GetRootLength(full);
        }
        else if (rootLength == 1 && Separator == '\\')
        {
            auto drive = GetPathRoot(Directory::GetCurrentDirectory());
            full = Combine(drive, full.substr(1));
            rootLength = drive.size();
        }

        if (!full.contains(L'.') || full.size() == rootLength) { return full; }

        // Anchor the suffix at a native root, keeping SF drive and remote prefixes
        // out of the host parser. No filesystem lookup or symlink resolution.
        auto suffix = full.substr(rootLength);
        if (!suffix.starts_with(Separator)) { suffix.insert(0, 1, Separator); }
        auto relative = PathFromUtf16(suffix).lexically_normal().relative_path();
        if (!relative.has_filename()) { relative = relative.parent_path(); }
        return Combine(full.substr(0, rootLength), SfPath(relative));
    }

    Result<std::wstring> Path::temp_path()
    {
        auto directory = opensf::os::temporary_directory();
        if (!directory) { return std::unexpected(FileAdapters::ToError(directory.error())); }
        auto path = SfPath(*directory);
        if (!path.ends_with(Separator)) { path.push_back(Separator); }
        return path;
    }

    ErrorCode Path::GetTempPathW(std::wstring & tempPath)
    {
        auto path = temp_path();
        if (!path) { return path.error(); }
        tempPath = std::move(*path);
        return ErrorCodeValue::Success;
    }

    void Path::CombineInPlace(std::string& path1, std::string const & path2, bool escapePath)
    {
        PathT<std::string>::CombineInPlace(path1, path2, escapePath);
    }

    void Path::CombineInPlace(std::wstring& path1, std::wstring const & path2, bool escapePath)
    {
        PathT<std::wstring>::CombineInPlace(path1, path2, escapePath);
    }

    std::string Path::Combine(std::string const & path1, std::string const & path2, bool escapePath)
    {
        return PathT<std::string>::Combine(path1, path2, escapePath);
    }

    std::wstring Path::Combine(std::wstring const & path1, std::wstring const & path2, bool escapePath)
    {
        return PathT<std::wstring>::Combine(path1, path2, escapePath);
    }

    bool Path::IsPathRooted(std::wstring const & path)
    {
        return PathT<std::wstring>::GetRootLength(path) > 0;
    }

    std::wstring Path::ConvertToNtPath(std::wstring const & filePath)
    {
        return SfPath(opensf::os::native_path(PathFromUtf16(filePath)));
    }

    std::wstring Path::GetModuleLocation(ModuleHandle hModule)
    {
        std::wstring buffer;
        Environment::GetModuleFileName(static_cast<Environment::ModuleHandle>(hModule), buffer);
        return buffer;
    }

    std::wstring Path::GetFilePathInModuleLocation(ModuleHandle hModule, std::wstring const& filename)
    {
        auto folder = PathFromUtf16(GetModuleLocation(hModule)).parent_path();
        return Combine(SfPath(folder), filename);
    }

    void Path::MakeAbsolute(std::wstring & file)
    {
        if (Path::IsPathRooted(file)) { return; }

        std::wstring path(Directory::GetCurrentDirectory());
        CombineInPlace(path, file);
        if (File::Exists(path))
        {
            file = path;
            return;
        }

        path.resize(0);
        Environment::GetExecutablePath(path);
        CombineInPlace(path, file);
        if(File::Exists(path))
        {
            file = path;
            return;
        }
    }

    bool Path::IsRegularFile(std::wstring const & path)
    {
        return File::Exists(path);
    }

    bool Path::IsRegularFile(std::string const & path)
    {
        return IsRegularFile(StringUtility::Utf8ToUtf16(path));
    }

    Result<std::wstring> Path::qualify(std::wstring const & path)
    {
        return opensf::os::qualify_path(PathFromUtf16(path)).transform(SfPath).transform_error(FileAdapters::ToError);
    }

    bool Path::IsRemotePath(std::wstring const & path)
    {
        return path.size() >= 2 && path[0] == Separator && path[1] == Separator;
    }

    char Path::GetPathSeparatorChar()
    {
        return Separator;
    }

    std::wstring Path::GetPathSeparatorWstr()
    {
        return std::wstring(1, Separator);
    }

    std::wstring Path::GetPathGlobalNamespaceWstr()
    {
        return Separator == '\\' ? L"\\??\\" : L"";
    }

    wchar_t Path::GetDriveLetter(std::wstring const & path)
    {
        std::wstring_view value(path);
        if (value.starts_with(L"\\\\?\\")) { value.remove_prefix(4); }
        return value.size() >= 2 && value[1] == L':' && IsValidDriveChar(value[0]) ? value[0] : L'\0';
    }

} // end namespace Common} // end namespace Common
