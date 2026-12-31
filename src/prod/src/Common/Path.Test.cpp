// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Path.h"
#include "Common/Directory.h"

import std;
import boost.ut;
import opensf.os.system;

namespace Common::TestPathsSuite
{
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    static const boost::ut::suite<"TestPathsSuite"> tests = []
    {
        "TestPathsSuite/TestEscapedCombinePath"_test = []
        {
            constexpr char separator = std::filesystem::path::preferred_separator;
            auto combined = std::string("some directory") + separator + "file.pid";
            expect(Path::Combine("some directory", "file.pid") == combined);
            expect(Path::Combine("some directory", "file.pid", true) == '"' + combined + '"');
            auto wide = std::wstring(combined.begin(), combined.end());
            expect(Path::Combine(L"some directory", L"file.pid") == wide);
            expect(Path::Combine(L"some directory", L"file.pid", true) == L'"' + wide + L'"');
            expect(Path::Combine(L"", wide, true) == L'"' + wide + L'"');
            expect(Path::Combine(wide, L"", true) == L'"' + wide + L'"');
            expect(Path::Combine(L"", L"", true).empty());
        };

        "TestPathsSuite/ChangeExtensionTest"_test = []
        {
            for (auto extension : {L".com", L"com"})
            {
                std::wstring path = L"c:\\asdfs\\pr.exe";
                Path::ChangeExtension(path, extension);
                expect(path == L"c:\\asdfs\\pr.com");
            }
            std::wstring package = L"store.v1/package";
            expect(Path::GetExtension(package).empty());
            Path::AddSfpkgExtension(package);
            expect(package == L"store.v1/package.sfpkg");
            std::string key = "C:\\keys.v2\\client";
            Path::ChangeExtension(key, "pem");
            expect(key == "C:\\keys.v2\\client.pem");
            expect(Path::GetExtension(L".hidden") == L".hidden");
        };

        "TestPathsSuite/GetDirectoryName"_test = []
        {
            expect(Path::GetDirectoryName(L"c:\\asdfs\\pr.exe") == L"c:\\asdfs");
            expect(Path::GetDirectoryName(L"\\\\asdfs\\share\\pr.exe") == L"\\\\asdfs\\share");
            expect(Path::GetDirectoryName(L"/asdfs/pr.exe") == L"/asdfs");
            expect(Path::GetDirectoryName(L"//asdfs/share/pr.exe") == L"//asdfs/share");
        };

        "TestPathsSuite/GetFileName"_test = []
        {
            for (auto path : {L"c:\\asdfs\\pr.exe", L"\\\\asdfs\\share\\pr.exe", L"/asdfs/pr.exe", L"//asdfs/share/pr.exe"})
            {
                expect(Path::GetFileName(path) == L"pr.exe");
                expect(Path::GetFileNameWithoutExtension(path) == L"pr");
            }
            expect(Path::GetFileName(L"file:package.xml") == L"package.xml");
            expect(Path::GetFileNameWithoutExtension("C:\\keys.v2\\client.pem") == "client");
        };

        "TestPathsSuite/GetModuleFileNameW"_test = []
        {
            auto executable = opensf::os::executable_path();
            expect(executable.has_value()) << fatal;
            auto expected = executable->u16string();
            expect(Path::GetModuleLocation(nullptr) == std::wstring(expected.begin(), expected.end()));
        };

        "TestPathsSuite/GetFilePathInModuleLocation"_test = []
        {
            auto executable = opensf::os::executable_path();
            expect(executable.has_value()) << fatal;
            auto expected = (executable->parent_path() / "hello.txt").u16string();
            auto path = Path::GetFilePathInModuleLocation(nullptr, L"hello.txt");
            expect(path == std::wstring(expected.begin(), expected.end()));
        };

        "TestPathsSuite/ConvertToNtPathTest"_test = []
        {
            expect(Path::ConvertToNtPath(L"path") == L"path");
            expect(Path::ConvertToNtPath(L"path\\\u4e2d/\U0001f30d") ==
                Path::Combine(Path::Combine(L"path", L"\u4e2d"), L"\U0001f30d"));
        };

        "TestPathsSuite/GetFullPathTest"_test = []
        {
            auto current = Directory::GetCurrentDirectory();
            auto expected = Path::Combine(current, L"test");
            expect(Path::GetFullPath(L"test") == expected);
            expect(Path::GetFullPath(Path::Combine(L".", L"test")) == expected);
            expect(Path::GetFullPath(Path::Combine(L"missing", Path::Combine(L"..", L"test"))) == expected);
            expect(Path::GetFullPath(expected + Path::GetPathSeparatorWstr() + Path::GetPathSeparatorWstr()) == expected);
            expect(Path::qualify(L".") == current);
        };

        "TestPathsSuite/GetPathRootTest"_test = []
        {
            expect(Path::GetPathRoot(L"c:") == L"c:");
            expect(Path::GetPathRoot(L"d:\\") == L"d:");
            expect(Path::GetPathRoot(L"e:\\test") == L"e:");
            expect(Path::GetPathRoot(L"F:\\test\\") == L"F:");
        };

        "TestPathsSuite/GetDriveLetterTest"_test = []
        {
            expect(Path::GetDriveLetter(L"c:") == L'c');
            expect(Path::GetDriveLetter(L"d:\\") == L'd');
            expect(Path::GetDriveLetter(L"e:\\test") == L'e');
            expect(Path::GetDriveLetter(L"F:\\test\\") == L'F');
            expect(Path::GetDriveLetter(L"\\\\?\\D:\\test") == L'D');
            expect(Path::GetDriveLetter(L"\\\\server\\share") == L'\0');
            expect(Path::GetDriveLetter(L"\\") == L'\0');
            expect(Path::GetDriveLetter(L"") == L'\0');
        };
    };
}
