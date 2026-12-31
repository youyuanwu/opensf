// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/File.h"
#include <cstdint>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "Common/ErrorCode.h"
#include "Common/Guid.h"
#include "Common/RealConsole.Linux.h"
#include <sys/stat.h>

import std;
import boost.ut;
import opensf.win32.errors;
import opensf.common.strings;
import opensf.common.formatting;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{

    static std::wstring const fprefix = L"FileTest-";

    class FileTests
    {
    };

    namespace FileTestsSuite
    {
    struct Cases : FileTests
    {
        void CreateHardLink();
        void OpenModesAndSeek();
        void FileAccessDiagnostics();
        void FileChmod();
        void FileOpenWithPermissions();
        void ReplaceFileNoBackup();
        void ReplaceFileWithBackup();
        void FlushFileVolume();
    };

#if defined(PLATFORM_UNIX)
    void Cases::OpenModesAndSeek()
    {
        auto path = fprefix + Guid::NewGuid().ToString();
        expect(!File::open(path)) << fatal;
        auto created = File::open(path, {FileMode::CreateNew, FileAccess::Write});
        expect(created.has_value()) << fatal;
        expect(created->write_all(std::as_bytes(std::span("abcd", 4))).has_value()) << fatal;
        expect(created->close().has_value() && !created->IsValid()) << fatal;
        expect(!File::open(path, {FileMode::CreateNew, FileAccess::Write})) << fatal;
        auto opened = File::open(path, {FileMode::OpenOrCreate, FileAccess::ReadWrite});
        expect(opened.has_value()) << fatal;
        auto & handle = *opened;
        expect(handle.seek(1, SeekOrigin::Begin) == 1u) << fatal;
        expect(handle.seek(1, SeekOrigin::Current) == 2u) << fatal;
        expect(handle.seek(-1, SeekOrigin::End) == 3u) << fatal;
        std::byte last[1]{};
        expect(handle.read(last) == 1u && last[0] == std::byte{'d'}) << fatal;
        expect(handle.read(last) == 0u) << fatal;
        expect(handle.seek(0, SeekOrigin::Begin) == 0u) << fatal;
        expect(handle.read(last) == 1u && last[0] == std::byte{'a'}) << fatal;
        constexpr std::int64_t largeOffset = (std::int64_t{1} << 32) + 17;
        expect(handle.seek(largeOffset, SeekOrigin::Begin) == largeOffset) << fatal;
        expect(handle.seek(-largeOffset, SeekOrigin::Current) == 0u) << fatal;
        expect(handle.size() == 4u) << fatal;
        auto invalid = handle.seek(INT64_MIN, SeekOrigin::End);
        expect(!invalid && invalid.error().value() == opensf::win32::NegativeSeek) << fatal;
        expect(handle.seek(0, SeekOrigin::Current) == 0u) << fatal;
        expect(handle.close().has_value()) << fatal;
        auto truncated = File::open(path, {FileMode::Truncate, FileAccess::Write});
        expect(truncated && truncated->size() == 0u) << fatal;
        expect(truncated->close().has_value()) << fatal;
        expect(File::Delete2(path).IsSuccess()) << fatal;
    }

    void Cases::CreateHardLink()
    {
            std::wstring fname = fprefix + Guid::NewGuid().ToString();
            auto linkFrom = File::open(fname, {FileMode::CreateNew});
            expect(linkFrom.has_value()) << fatal;

            std::wstring linkName = fprefix + Guid::NewGuid().ToString();
            auto linked = File::create_hard_link(linkName, fname);
            expect(linked) << fatal;

            auto linkedAgain = File::create_hard_link(linkName, fname);
            expect(!linkedAgain) << fatal;

            expect(File::Exists(linkName)) << fatal;

            expect(File::Delete2(fname).ReadValue() == ErrorCodeValue::Success) << fatal;
            expect(!File::Exists(fname)) << fatal;
            expect(File::Exists(linkName)) << fatal;

            expect(File::Delete2(linkName).ReadValue() == ErrorCodeValue::Success) << fatal;
            expect(!File::Exists(linkName)) << fatal;
    }

    void Cases::FileAccessDiagnostics()
    {
        auto dstr = File::GetFileAccessDiagnostics("/tmp");
        RealConsole c;
        c.WriteLine("file access diagnostistics: {0}", dstr);
        expect(!dstr.empty()) << fatal;
    }

    void Cases::FileChmod()
    {
        std::wstring wfname = fprefix + Guid::NewGuid().ToString();

        char c = 'a';
        std::size_t dataSize = sizeof(c);
        {
            auto file = File::open(wfname, {FileMode::OpenOrCreate, FileAccess::Write});
            expect(file.has_value()) << fatal;

            expect(file->write_all(std::as_bytes(std::span(&c, 1))).has_value()) << fatal;
            expect(File::require(file->size()) == (std::int64_t)dataSize) << fatal;
        }

        // change permissions so only user can read and write
        std::string fname = StringUtility::Utf16ToUtf8(wfname);
        int err = chmod(fname.c_str(), S_IRUSR | S_IWUSR);
        expect(err == 0) << fatal;

        // check the permissions
        struct stat stat_data;
        err = stat(fname.c_str(), &stat_data);
        expect(err == 0) << "Unable to retrive stat data." << fatal;

        mode_t mode = stat_data.st_mode;
        expect(mode & S_IRUSR) << "User read permission not set." << fatal;
        expect(mode & S_IWUSR) << "User write permission not set." << fatal;
        expect(mode & ~S_IXUSR) << "User execute permission set." << fatal;
        expect(mode & ~S_IRGRP) << "Group read permission set." << fatal;
        expect(mode & ~S_IWGRP) << "Group write permission set." << fatal;
        expect(mode & ~S_IXGRP) << "Group execute permission set." << fatal;
        expect(mode & ~S_IROTH) << "Others read permission set." << fatal;
        expect(mode & ~S_IWOTH) << "Others write permission set." << fatal;
        expect(mode & ~S_IXOTH) << "Others execute permission set." << fatal;

        // ensure the file can be opened and read from
        char r;
        {
            auto file = File::open(wfname, {FileMode::OpenOrCreate, FileAccess::Read});
            expect(file.has_value()) << fatal;

            expect(file->read_exact(std::as_writable_bytes(std::span(&r, 1))).has_value()) << fatal;
            expect(r == 'a') << fatal;
        }
    }

    void Cases::FileOpenWithPermissions()
    {
        std::wstring wfname = fprefix + Guid::NewGuid().ToString();
        std::string fname = StringUtility::Utf16ToUtf8(wfname);

        int fd = open(fname.c_str(), O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
        expect(fd != -1) << "Unable to open file." << fatal;

        int err = close(fd);
        expect(err == 0) << fatal;

        // verify the permissions
        struct stat stat_data;
        err = stat(fname.c_str(), &stat_data);
        expect(err == 0) << "Unable to retrive stat data." << fatal;

        mode_t mode = stat_data.st_mode;
        expect(mode & S_IRUSR) << "User read permission not set." << fatal;
        expect(mode & S_IWUSR) << "User write permission not set." << fatal;
        expect(mode & ~S_IXUSR) << "User execute permission set." << fatal;
        expect(mode & ~S_IRGRP) << "Group read permission set." << fatal;
        expect(mode & ~S_IWGRP) << "Group write permission set." << fatal;
        expect(mode & ~S_IXGRP) << "Group execute permission set." << fatal;
        expect(mode & ~S_IROTH) << "Others read permission set." << fatal;
        expect(mode & ~S_IWOTH) << "Others write permission set." << fatal;
        expect(mode & ~S_IXOTH) << "Others execute permission set." << fatal;
    }
#endif // defined(PLATFORM_UNIX)

    void Cases::ReplaceFileNoBackup()
    {
        std::wstring guid = Guid::NewGuid().ToString();
        std::wstring original = fprefix + L"-original-" + guid;
        {
            auto originalFile = File::open(original, {FileMode::CreateNew});
            expect(originalFile.has_value()) << fatal;
            expect(File::require(originalFile->size()) == (std::int64_t)0) << fatal;
        }

        std::wstring replacement = fprefix + L"-replacement-" + guid;
        char c = 'a';
        std::size_t dataSize = sizeof(c);
        {
            auto replacementFile = File::open(replacement, {FileMode::CreateNew, FileAccess::Write});
            expect(replacementFile.has_value()) << fatal;

            expect(replacementFile->write_all(std::as_bytes(std::span(&c, 1))).has_value()) << fatal;
            expect(File::require(replacementFile->size()) == (std::int64_t)dataSize) << fatal;
        }

        auto err = File::Replace(original, replacement, L"", true);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;

        expect(!File::Exists(replacement)) << fatal;

        expect(File::size(original) == dataSize) << fatal;

        expect(File::Delete2(original).ReadValue() == ErrorCodeValue::Success) << fatal;
    }

    void Cases::ReplaceFileWithBackup()
    {
        std::wstring guid = Guid::NewGuid().ToString();
        std::wstring original = fprefix + L"-original-" + guid;
        std::int64_t originalFileSize = 0;
        {
            auto originalFile = File::open(original, {FileMode::CreateNew});
            expect(originalFile.has_value()) << fatal;
            expect(File::require(originalFile->size()) == originalFileSize) << fatal;
        }

        std::wstring replacement = fprefix + L"-replacement-" + guid;
        char c = 'a';
        std::size_t dataSize = sizeof(c);
        {
            auto replacementFile = File::open(replacement, {FileMode::CreateNew, FileAccess::Write});
            expect(replacementFile.has_value()) << fatal;

            expect(replacementFile->write_all(std::as_bytes(std::span(&c, 1))).has_value()) << fatal;
            expect(File::require(replacementFile->size()) == (std::int64_t)dataSize) << fatal;
        }

        std::wstring backup = fprefix + L"-backup-" + guid;
        auto err = File::Replace(original, replacement, backup, true);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;

        expect(!File::Exists(replacement)) << fatal;

        expect(File::size(original) == dataSize) << fatal;

        expect(File::Exists(backup)) << fatal;
        expect(File::size(backup) == originalFileSize) << fatal;

        expect(File::Delete2(original).ReadValue() == ErrorCodeValue::Success) << fatal;
        expect(File::Delete2(backup).ReadValue() == ErrorCodeValue::Success) << fatal;
    }

#if !defined(PLATFORM_UNIX)
    void Cases::FlushFileVolume()
    {
        // Find valid system drive
        WCHAR drive = NULL;
        std::wstring rootPath(L"");
        for (WCHAR testDrive = L'a'; testDrive <= L'z'; testDrive++)
        {
            rootPath = testDrive;
            rootPath.append(L":\\");
            if (Directory::Exists(rootPath))
            {
                drive = testDrive;
                break;
            }
        }
        expect(drive != NULL) << fatal;

        // Flush
        ErrorCode error(ErrorCodeValue::Success);
        error = File::FlushVolume(drive);
        expect(error.IsSuccess()) << Common::formatString("{0}", wformatString("FlushVolume failed against {0} drive with error {1}", drive, error).c_str()) << fatal;

        error = File::FlushVolume(NULL);
        expect(error.IsError(ErrorCodeValue::ArgumentNull)) << Common::formatString("{0}", wformatString("FlushVolume did not receive correct errorcode {0} for null drive.", drive, error).c_str()) << fatal;

        error = File::FlushVolume(L'.');
        expect(error.IsWin32Error(ERROR_FILE_NOT_FOUND)) << Common::formatString("{0}", wformatString("FlushVolume did not receive correct errorcode {0} for incorrect volume.", drive, error).c_str()) << fatal;
    }
#endif

    static const boost::ut::suite<"FileTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
#if defined(PLATFORM_UNIX)
        "FileTestsSuite/OpenModesAndSeek"_test = [] { Cases().OpenModesAndSeek(); };
        "FileTestsSuite/CreateHardLink"_test = [] { Cases().CreateHardLink(); };
        "FileTestsSuite/FileAccessDiagnostics"_test = [] { Cases().FileAccessDiagnostics(); };
        "FileTestsSuite/FileChmod"_test = [] { Cases().FileChmod(); };
        "FileTestsSuite/FileOpenWithPermissions"_test = [] { Cases().FileOpenWithPermissions(); };
#endif
        "FileTestsSuite/ReplaceFileNoBackup"_test = [] { Cases().ReplaceFileNoBackup(); };
        "FileTestsSuite/ReplaceFileWithBackup"_test = [] { Cases().ReplaceFileWithBackup(); };
#if !defined(PLATFORM_UNIX)
        "FileTestsSuite/FlushFileVolume"_test = [] { Cases().FlushFileVolume(); };
#endif
    };
    }
} // end namespace Common
