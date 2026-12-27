// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Path.h"
#include <string>
#include <ktl.h>
#include <stddef.h>
#include <windows.h>
#include "Common/Directory.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    class TestPaths
    {
    };

    namespace TestPathsSuite
    {
    struct Cases : TestPaths
    {
        void TestEscapedCombinePath();
        void ChangeExtensionTest();
        void GetDirectoryName();
        void GetFileName();
        void GetModuleFileName();
        void GetFilePathInModuleLocation();
        void ConvertToNtPathTest();
        void GetFullPathTest();
        void GetPathRootTest();
        void GetDriveLetterTest();
    };

    void Cases::TestEscapedCombinePath()
    {
#if !defined(PLATFORM_UNIX)
        std::wstring path1 = L"c:\\Some directory location here\\logDir";
        std::wstring path2 = L"MyFileName.pid";

        std::wstring combinedPath = Path::Combine(path1, path2, true /*escapePath*/);
        expect(combinedPath == L"\"c:\\Some directory location here\\logDir\\MyFileName.pid\"") << fatal;

        combinedPath = Path::Combine(path1, path2, false /*escapePath*/);
        expect(combinedPath == L"c:\\Some directory location here\\logDir\\MyFileName.pid") << fatal;

        std::string path1MultiByte = "c:\\Some directory location here\\logDir";
        std::string path2MultiByte = "MyFileName.pid";

        std::string combinedPathMultiByte = Path::Combine(path1MultiByte, path2MultiByte, true /*escapePath*/);
        expect(combinedPathMultiByte == "\"c:\\Some directory location here\\logDir\\MyFileName.pid\"") << fatal;

        combinedPathMultiByte = Path::Combine(path1MultiByte, path2MultiByte, false /*escapePath*/);
        expect(combinedPathMultiByte == "c:\\Some directory location here\\logDir\\MyFileName.pid") << fatal;

        path1 = L"";
        path2 = L"c:\\Some directory location here\\logDir";
        combinedPath = Path::Combine(path1, path2, true /*escapePath*/);
        expect(combinedPath == L"\"c:\\Some directory location here\\logDir\"") << fatal;

        path1 = L"c:\\Some directory location here\\logDir";
        path2 = L"";
        combinedPath = Path::Combine(path1, path2, true /*escapePath*/);
        expect(combinedPath == L"\"c:\\Some directory location here\\logDir\"") << fatal;

        path1 = L"";
        path2 = L"";
        combinedPath = Path::Combine(path1, path2, true /*escapePath*/);
        expect(combinedPath == L"") << fatal;
#else

        std::wstring path1 = L"//Some_directory_location_here//logDir";
        std::wstring path2 = L"MyFileName.pid";

        std::wstring combinedPath = Path::Combine(path1, path2, true /*escapePath*/);
        expect(combinedPath == L"\"//Some_directory_location_here//logDir/MyFileName.pid\"") << fatal;

        combinedPath = Path::Combine(path1, path2, false /*escapePath*/);
        expect(combinedPath == L"//Some_directory_location_here//logDir/MyFileName.pid") << fatal;

        std::string path1MultiByte = "//Some_directory_location_here//logDir";
        std::string path2MultiByte = "MyFileName.pid";

        std::string combinedPathMultiByte = Path::Combine(path1MultiByte, path2MultiByte, true /*escapePath*/);
        expect(combinedPathMultiByte == "\"//Some_directory_location_here//logDir/MyFileName.pid\"") << fatal;

        combinedPathMultiByte = Path::Combine(path1MultiByte, path2MultiByte, false /*escapePath*/);
        expect(combinedPathMultiByte == "//Some_directory_location_here//logDir/MyFileName.pid") << fatal;

        path1 = L"";
        path2 = L"//Some_directory_location_here//logDir";
        combinedPath = Path::Combine(path1, path2, true /*escapePath*/);
        expect(combinedPath == L"\"//Some_directory_location_here//logDir\"") << fatal;

        path1 = L"//Some_directory_location_here//logDir";
        path2 = L"";
        combinedPath = Path::Combine(path1, path2, true /*escapePath*/);
        expect(combinedPath == L"\"//Some_directory_location_here//logDir\"") << fatal;

        path1 = L"";
        path2 = L"";
        combinedPath = Path::Combine(path1, path2, true /*escapePath*/);
        expect(combinedPath == L"") << fatal;

#endif
    }

    void Cases::ChangeExtensionTest()
    {
        std::wstring path;

        path = L"c:\\asdfsd\\pr.exe";
        Path::ChangeExtension(path, L".com");
        expect(path == L"c:\\asdfsd\\pr.com") << fatal;

        path = L"c:\\asdfsd\\pr.exe";
        Path::ChangeExtension(path, L"com");
        expect(path == L"c:\\asdfsd\\pr.com") << fatal;
    }

    void Cases::GetDirectoryName()
    {
#if !defined(PLATFORM_UNIX)
        expect(Path::GetDirectoryName(L"c:\\asdfs\\pr.exe") == L"c:\\asdfs") << fatal;
        expect(Path::GetDirectoryName(L"\\\\asdfs\\share\\pr.exe") == L"\\\\asdfs\\share") << fatal;
#else
        expect(Path::GetDirectoryName(L"/asdfs/pr.exe") == L"/asdfs") << fatal;
        expect(Path::GetDirectoryName(L"//asdfs/share/pr.exe") == L"//asdfs/share") << fatal;
#endif
    }

    void Cases::GetFileName()
    {
#if !defined(PLATFORM_UNIX)
        expect(Path::GetFileName(L"c:\\asdfs\\pr.exe") == L"pr.exe") << fatal;
        expect(Path::GetFileName(L"\\\\asdfs\\share\\pr.exe") == L"pr.exe") << fatal;

        expect(Path::GetFileNameWithoutExtension(L"c:\\asdfs\\pr.exe") == L"pr") << fatal;
        expect(Path::GetFileNameWithoutExtension(L"\\\\asdfs\\share\\pr.exe") == L"pr") << fatal;
#else
        expect(Path::GetFileName(L"/asdfs/pr.exe") == L"pr.exe") << fatal;
        expect(Path::GetFileName(L"//asdfs/share/pr.exe") == L"pr.exe") << fatal;

        expect(Path::GetFileNameWithoutExtension(L"/asdfs/pr.exe") == L"pr") << fatal;
        expect(Path::GetFileNameWithoutExtension(L"//asdfs/share/pr.exe") == L"pr") << fatal;
#endif
    }

    void Cases::GetModuleFileName()
    {
        std::wstring path = Path::GetModuleLocation(NULL);

        WCHAR buffer[1024];
        expect(::GetModuleFileName(NULL, buffer, ARRAYSIZE(buffer)) != 0) << fatal;
        expect(path == buffer) << fatal;
    }

    void Cases::GetFilePathInModuleLocation()
    {
        const std::wstring filename = L"hello.txt";
        std::wstring path = Path::GetModuleLocation(NULL);

        WCHAR buffer[1024];
        expect(::GetModuleFileName(NULL, buffer, ARRAYSIZE(buffer)) != 0) << fatal;
        ::PathRemoveFileSpec(buffer);

        WCHAR bufferCombined[1024];
        ::PathCombine(bufferCombined, buffer, filename.c_str());

        std::wstring pathInModuleLocation = Path::GetFilePathInModuleLocation(NULL, filename);
        expect(pathInModuleLocation == bufferCombined) << fatal;
    }

    void Cases::ConvertToNtPathTest()
    {
#if !defined(PLATFORM_UNIX)
        expect(Path::ConvertToNtPath(L"D:\\path") == L"\\\\?\\D:\\path") << fatal;
        expect(Path::ConvertToNtPath(L"\\\\server\\share") == L"\\\\?\\UNC\\server\\share") << fatal;
        expect(Path::ConvertToNtPath(L"D:\\path\\\\abc") == L"\\\\?\\D:\\path\\abc") << fatal;
        expect(Path::ConvertToNtPath(L"\\\\?\\D:\\path") == L"\\\\?\\D:\\path") << fatal;
        expect(Path::ConvertToNtPath(L"path") == L"path") << fatal;
        expect(Path::ConvertToNtPath(L"D:\\path\\..\\abc") == L"D:\\path\\..\\abc") << fatal;
#else
        expect(Path::ConvertToNtPath(L"//server/share") == L"//server/share") << fatal;
        expect(Path::ConvertToNtPath(L"/path/abc") == L"/path/abc") << fatal;
        expect(Path::ConvertToNtPath(L"path/abc") == L"path/abc") << fatal;
        expect(Path::ConvertToNtPath(L"path") == L"path") << fatal;
#endif
    }

    void Cases::GetFullPathTest()
    {
        std::wstring workingDirectory = L"test";
        std::wstring fullPath = Path::Combine(Directory::GetCurrentDirectory(), workingDirectory);
        expect(Path::GetFullPath(workingDirectory) == fullPath) << fatal;

#if !defined(PLATFORM_UNIX)
        expect(Path::GetFullPath(L"c:\\test\\") == L"c:\\test") << fatal;
        expect(Path::GetFullPath(L"c:\\test\\\\") == L"c:\\test") << fatal;
#else
        expect(Path::GetFullPath(L"./test") == fullPath) << fatal;
        expect(Path::GetFullPath(L"test") == fullPath) << fatal;
        expect(Path::GetFullPath(L"/home/test") == L"/home/test") << fatal;
#endif
    }

// Tests for apis implemented only on Windows
#if !defined(PLATFORM_UNIX)
    void Cases::GetPathRootTest()
    {
        expect(Path::GetPathRoot(L"c:") == L"c:") << fatal;
        expect(Path::GetPathRoot(L"d:\\") == L"d:") << fatal;
        expect(Path::GetPathRoot(L"e:\\test") == L"e:") << fatal;
        expect(Path::GetPathRoot(L"F:\\test\\") == L"F:") << fatal;
    }

    void Cases::GetDriveLetterTest()
    {
        expect(Path::GetDriveLetter(L"c:") == L'c') << fatal;
        expect(Path::GetDriveLetter(L"d:\\") == L'd') << fatal;
        expect(Path::GetDriveLetter(L"e:\\test") == L'e') << fatal;
        expect(Path::GetDriveLetter(L"F:\\test\\") == L'F') << fatal;
        expect(Path::GetDriveLetter(L"\\") == NULL) << fatal;
        expect(Path::GetDriveLetter(L"") == NULL) << fatal;
    }
#endif

    static const boost::ut::suite<"TestPathsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestPathsSuite/TestEscapedCombinePath"_test = [] { Cases().TestEscapedCombinePath(); };
        "TestPathsSuite/ChangeExtensionTest"_test = [] { Cases().ChangeExtensionTest(); };
        "TestPathsSuite/GetDirectoryName"_test = [] { Cases().GetDirectoryName(); };
        "TestPathsSuite/GetFileName"_test = [] { Cases().GetFileName(); };
        "TestPathsSuite/GetModuleFileNameW"_test = [] { Cases().GetModuleFileName(); };
        "TestPathsSuite/GetFilePathInModuleLocation"_test = [] { Cases().GetFilePathInModuleLocation(); };
        "TestPathsSuite/ConvertToNtPathTest"_test = [] { Cases().ConvertToNtPathTest(); };
        "TestPathsSuite/GetFullPathTest"_test = [] { Cases().GetFullPathTest(); };
#if !defined(PLATFORM_UNIX)
        "TestPathsSuite/GetPathRootTest"_test = [] { Cases().GetPathRootTest(); };
        "TestPathsSuite/GetDriveLetterTest"_test = [] { Cases().GetDriveLetterTest(); };
#endif
    };
    }
} // end namespace Common
