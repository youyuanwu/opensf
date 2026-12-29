// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>
#include <vector>
#if defined(PLATFORM_UNIX)
struct _WIN32_FIND_DATAW;
using WIN32_FIND_DATA = _WIN32_FIND_DATAW;
#else
#include <windows.h>
#endif
#include "Common/IntegerTypes.h"
#include "Common/macro.h"
#include "Common/TimeSpan.h"

#if defined(PLATFORM_UNIX)
// Keep both spellings visible regardless of SDK macro include order.
#pragma push_macro("CreateDirectory")
#pragma push_macro("GetCurrentDirectory")
#pragma push_macro("SetCurrentDirectory")
#undef CreateDirectory
#undef GetCurrentDirectory
#undef SetCurrentDirectory
#endif

namespace Common
{
    class DateTime;

    class ErrorCode;

    class Directory
    {
        DENY_COPY(Directory);
    public:
        static inline void CreateDirectoryW(
            std::wstring const & path)
        {
            Directory::Create(path);
        }

        static void Create(
            std::wstring const & path);

        static ErrorCode Create2(std::string const & path);
        static ErrorCode Create2(std::wstring const & path);

        static ErrorCode Delete(
            std::wstring const & path,
            bool recursive);

        static ErrorCode Delete(
            std::wstring const & path,
            bool recursive,
            bool deleteReadOnlyFiles);

        static ErrorCode Delete_WithRetry(
            std::wstring const & path, 
            bool recursive, 
            bool deleteReadOnlyFiles);

        static bool Exists(
            std::string const & path);
        static bool Exists(
            std::wstring const & path);

        static ErrorCode Exists(
            std::wstring const & path,
            bool& exists);

        static std::wstring GetCurrentDirectoryW();

        static void SetCurrentDirectoryW(
            std::wstring const & path);

#if defined(PLATFORM_UNIX)
        static void CreateDirectory(std::wstring const & path) { CreateDirectoryW(path); }
        static std::wstring GetCurrentDirectory() { return GetCurrentDirectoryW(); }
        static void SetCurrentDirectory(std::wstring const & path) { SetCurrentDirectoryW(path); }
#endif

        static ErrorCode Copy(std::wstring const & src, std::wstring const & dest, bool overWrite);

        static ErrorCode SafeCopy(
            std::wstring const & src,
            std::wstring const & dest,
            bool overWrite,
            Common::TimeSpan const timeout = TimeSpan::Zero);

        static ErrorCode Rename(std::wstring const & src, std::wstring const & dest, bool const overwrite = false);

        static ErrorCode Rename_WithRetry(std::wstring const & src, std::wstring const & dest, bool const overwrite = false);

        static std::vector<std::wstring> GetSubDirectories(std::wstring const & path);
        static std::vector<std::wstring> GetSubDirectories(std::wstring const & path, std::wstring const & pattern, bool fullPath, bool topDirectoryOnly);

        static std::vector<std::wstring> GetFiles(std::wstring const & path);
        static std::vector<std::string> GetFiles(std::string const & path, std::string const & pattern, bool fullPath, bool topDirectoryOnly);
        static std::vector<std::wstring> GetFiles(std::wstring const & path, std::wstring const & pattern, bool fullPath, bool topDirectoryOnly);

        static std::vector<std::wstring> Find(std::wstring const & path, std::wstring const & filePattern, uint expectedFileCount, bool findRecursively);
        static std::map<std::wstring, WIN32_FIND_DATA> FindWithFileProperties(std::wstring const & path, std::wstring const & filePattern, uint expectedFileCount, bool findRecursively);

        static ErrorCode GetLastWriteTime(std::wstring const & path, DateTime & lastWriteTime);

        static ErrorCode Echo(std::wstring const & src, std::wstring const & dest, Common::TimeSpan const timeout = TimeSpan::Zero);

        static bool IsSymbolicLink(std::wstring const & path);

        static int64 GetSize(std::wstring const & path);

        static ErrorCode CreateArchive(std::wstring const & src, std::wstring const & dest);
        static ErrorCode ExtractArchive(std::wstring const & src, std::wstring const & dest);

    private:
        Directory() { } // deny construction

#if defined(PLATFORM_UNIX)
        static int TryZipDirectory(wchar_t const * srcDirectoryPath, wchar_t const * destZipFileName, wchar_t * errorMessageBuffer, int errorMessageBufferSize);
        static int TryUnzipDirectory(wchar_t const * srcFileName, wchar_t const * destDirectoryPath, wchar_t * errorMessageBuffer, int errorMessageBufferSize);
#endif

        static ErrorCode DeleteInternal(
            std::wstring const & path,
            bool recursive,
            bool deleteReadOnlyFiles);

        static ErrorCode MoveFile(const std::wstring & src, const std::wstring & dest, bool overwrite);

        static bool HasFileLockExtension(std::wstring const & fileName);

        static std::vector<std::wstring> GetSubDirectoriesInternal(std::wstring const & path, std::wstring const & pattern, bool fullPath);
        static std::vector<std::wstring> GetFilesInternal(std::wstring const & path, std::wstring const & pattern, bool fullPath);

        static void GetSubDirectoriesHelper(std::wstring const & path, std::wstring const & pattern, bool fullPath, std::vector<std::wstring> & result);
        static void GetFilesHelper(std::wstring const & path, std::wstring const & pattern, bool fullPath, std::vector<std::wstring> & result);

        static const int DirectoryOperationMaxRetryCount;
        static const int DirectoryOperationRetryIntervalInMillis;
    };
}

#if defined(PLATFORM_UNIX)
#pragma pop_macro("SetCurrentDirectory")
#pragma pop_macro("GetCurrentDirectory")
#pragma pop_macro("CreateDirectory")
#endif
