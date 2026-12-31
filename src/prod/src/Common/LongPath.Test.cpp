// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Directory.h"
#include "Common/File.h"
#include "Common/Path.h"
#include "Common/StringLiteral.h"
#include "Common/Utility.h"

import std;
import boost.ut;
import opensf.common.strings;

using boost::ut::expect;
using boost::ut::fatal;

Common::StringLiteral const TraceType = "LongPathTest";
#define LONG_PATH_LENGTH 500

#if !defined(PLATFORM_UNIX)
#define PATH_SEPARATOR_C '\\'
#define PATH_SEPARATOR_S L"\\"
#else
#define PATH_SEPARATOR_C '/'
#define PATH_SEPARATOR_S L"/"
#endif

namespace Common
{
    using std::wstring;

    // Tests LongPath
    class TestLongPath
    {
    protected:
        void VerifyPath(const std::wstring & childPath, const std::wstring & root);
        static std::wstring TestLongPath::BuildLongPath(std::wstring & basePath, wchar_t charToFill = 'x', int dirSize = 100);
        std::wstring ConvertToRemotePath(const std::wstring & path);
        void VerifyGetFiles(const std::wstring & path, bool recursive, int exepectResultSize);
        void VerifyGetSubDirectories(const std::wstring & path, bool recursive, int expectResultSize);
    };

    namespace TestLongPathSuite
    {
    struct Cases : TestLongPath
    {
        void VerifyRegularPaths();
        void VerifyLocalLongPath();
        void VerifyRemoteLongPath();
    };

    void Cases::VerifyRegularPaths()
    {
        std::wstring absolutePath = Path::Combine(Directory::GetCurrentDirectoryW(), L"LongPath.test");
        VerifyPath(absolutePath, absolutePath);

        std::wstring relativePath = L"LongPath.test";
        VerifyPath(relativePath, relativePath);

#if !defined(PLATFORM_UNIX)
// Note: Does not make much sense to verify creation of folder: /LongPath.test
        std::wstring relativePathWithALeadingSlash = PATH_SEPARATOR_S L"LongPath.test";
        VerifyPath(relativePathWithALeadingSlash, relativePathWithALeadingSlash);
#endif
    }

    void Cases::VerifyLocalLongPath()
    {
        std::wstring basePath;
        std::wstring longPath = TestLongPath::BuildLongPath(basePath);
        TestLongPath::VerifyPath(longPath, basePath);
    }

    void Cases::VerifyRemoteLongPath()
    {
#if !defined(PLATFORM_UNIX)
// Note: Remote path is Windows only feature
        std::wstring basePath;
        std::wstring longPath = TestLongPath::BuildLongPath(basePath);
        TestLongPath::VerifyPath(TestLongPath::ConvertToRemotePath(longPath),
            TestLongPath::ConvertToRemotePath((basePath)));
#endif
    }

    static const boost::ut::suite<"TestLongPathSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestLongPathSuite/VerifyRegularPaths"_test = [] { Cases().VerifyRegularPaths(); };
        "TestLongPathSuite/VerifyLocalLongPath"_test = [] { Cases().VerifyLocalLongPath(); };
        "TestLongPathSuite/VerifyRemoteLongPath"_test = [] { Cases().VerifyRemoteLongPath(); };
    };
    }

    void TestLongPath::VerifyPath(const std::wstring & childPath, const std::wstring & root)
    {
        std::wstring longFilePath = Path::Combine(childPath, L"abc.txt");
        std::wstring copyFilePath = Path::Combine(childPath, L"abc_copy.txt");
        std::wstring moveFilePath = Path::Combine(childPath, L"abc_moved.txt");

        expect(Directory::Create2(childPath).IsSuccess()) << fatal;
        expect(Directory::Exists(childPath)) << fatal;
        if (StringUtility::CompareCaseInsensitive(childPath, root) != 0)
        {
            VerifyGetSubDirectories(root, false, 1);
            VerifyGetSubDirectories(root, true, 4);
        }
        else
        {
            VerifyGetSubDirectories(root, false, 0);
            VerifyGetSubDirectories(root, true, 0);
        }

        std::unique_ptr<File> file = std::make_unique<File>();
        expect(file->TryOpen(longFilePath, FileMode::CreateNew, FileAccess::ReadWrite).IsSuccess()) << fatal;
        expect(File::Exists(longFilePath)) << fatal;
        expect(file->Close2().IsSuccess()) << fatal;

        if (StringUtility::CompareCaseInsensitive(childPath, root) != 0)
        {
            VerifyGetFiles(root, false, 0);
        }
        else
        {
            VerifyGetFiles(root, false, 1);
        }

        VerifyGetFiles(childPath, false, 1);
        VerifyGetFiles(root, true, 1);

        expect(File::Copy(longFilePath, copyFilePath, true).IsSuccess()) << fatal;
        expect(File::Exists(copyFilePath)) << fatal;
        VerifyGetFiles(childPath, false, 2);
        VerifyGetFiles(root, true, 2);

        File::Move(longFilePath, moveFilePath);
        expect(File::Exists(moveFilePath)) << fatal;
        expect(!File::Exists(longFilePath)) << fatal;
        VerifyGetFiles(childPath, false, 2);
        VerifyGetFiles(root, true, 2);

        expect(File::Delete2(moveFilePath).IsSuccess()) << fatal;
        expect(!File::Exists(moveFilePath)) << fatal;
        VerifyGetFiles(childPath, false, 1);
        VerifyGetFiles(root, true, 1);

        expect(Directory::Delete(root, true).IsSuccess()) << fatal;
        expect(!Directory::Exists(childPath)) << fatal;
        VerifyGetSubDirectories(root, false, 0);
        VerifyGetSubDirectories(root, true, 0);
    }

    void TestLongPath::VerifyGetFiles(const std::wstring & path, bool recursive, int exepectResultSize)
    {
        std::vector<std::wstring> result;
        if (recursive)
        {
            result = Directory::GetFiles(path, L"*", true, false);
        }
        else
        {
            result = Directory::GetFiles(path);
        }

#if !defined(PLATFORM_UNIX)
// Note: file find not implemented on Linux
        expect(exepectResultSize == result.size()) << fatal;
#endif
    }

    void TestLongPath::VerifyGetSubDirectories(const std::wstring & path, bool recursive, int exepectResultSize)
    {
        std::vector<std::wstring> result;
        if (recursive)
        {
            result = Directory::GetSubDirectories(path, L"*", true, false);
        }
        else
        {
            result = Directory::GetSubDirectories(path);
        }

#if !defined(PLATFORM_UNIX)
// Note: file find not implemented on Linux
        expect(exepectResultSize == result.size()) << fatal;
#endif
    }

    std::wstring TestLongPath::BuildLongPath(std::wstring & basePath, wchar_t charToFill, int dirSize)
    {
        std::wstring path(LONG_PATH_LENGTH + 1, charToFill);
        // each individual directory name is still limited to 255
        for (int i = dirSize; i < LONG_PATH_LENGTH; i = i + dirSize)
        {
            path[i] = PATH_SEPARATOR_C;
        }
        std::wstring::size_type index = path.find_first_of(PATH_SEPARATOR_S);
        basePath = Path::Combine(Directory::GetCurrentDirectoryW(), path.substr(0, index));
        return Path::Combine(Directory::GetCurrentDirectoryW(), path);
    }

    std::wstring TestLongPath::ConvertToRemotePath(const std::wstring & path)
    {
        std::wstring remotePath(path);
        // Converting to a remote path i.e. if the local path is d:\abc, 
        // corresponding remote path would be \\localhost\d$\abc
        remotePath.insert(0, L"\\\\localhost\\");
        StringUtility::Replace<std::wstring>(remotePath, L":", L"$");
        return remotePath;
    }
}
