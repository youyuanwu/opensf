// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Directory.h"
#include "Common/Config.h"
#include "Common/ErrorCodeValue.h"
#include "Common/File.h"
#include "Common/FileAdapters.h"
#include "Common/Path.h"
#include "Common/StringLiteral.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.os.file;

using boost::ut::expect;
using boost::ut::fatal;

Common::StringLiteral const TraceType("DirectoryTest");

namespace Common
{
    class DirectoryTest
    {
    protected:
        static StringLiteral const TestSource;
        static StringLiteral const TestRootDir;

        DirectoryTest() { expect(MethodSetup()) << fatal; }
        bool MethodSetup();
        ~DirectoryTest() { expect(MethodCleanup()) << fatal; }
        bool MethodCleanup();

        void CreateTestDirectory(
            std::wstring const & rootDirName,
            std::wstring const & fileNamePrefix,
            std::wstring const & subDirPrefix,
            int fileCount,
            int subDirCount,
            int dirDepth,
            std::wstring const & fileExt = L"");

        void VerifyTestDirectoryExists(
            std::wstring const & rootDirName,
            std::wstring const & fileNamePrefix,
            std::wstring const & subDirPrefix,
            int fileCount,
            int subDirCount,
            int dirDepth,
            std::wstring const & fileExt = L"");

        void VerifyTestDirectoryNotExists(
            std::wstring const & rootDirName);

        void VerifyFileExists(
            std::wstring const & fileName);

        void VerifyFileNotExists(
            std::wstring const & fileName);

        static std::wstring GetTestRootDir();
    };

    StringLiteral const DirectoryTest::TestSource("DirectoryTest");
    StringLiteral const DirectoryTest::TestRootDir("DirectoryTest_Root");

    namespace DirectoryTestSuite
    {
    struct Cases : DirectoryTest
    {
        void ArchiveTest();
        void ArchivePathsTest();
        void ArchiveFailureTest();
        void DeleteTest();
        void GetSubDirectoriesTest();
        void GetFilesInDirectoriesTest();
        void ReplaceDirectoryTest();
    };

    void Cases::ArchiveTest()
    {
        Trace.WriteInfo(DirectoryTest::TestSource, "*** ArchiveTest");

        // Replace non-existent destination

        auto srcRoot = Path::Combine(GetTestRootDir(), L"ArchiveTestRoot");
        
        int fileCount = 5;
        int subDirCount = 5;
        int subDirDepth = 3;

        std::wstring src = Path::Combine(GetTestRootDir(), L"Directory.src");
        std::wstring zip = Path::Combine(GetTestRootDir(), L"Directory.zip");
        std::wstring zip2 = Path::Combine(GetTestRootDir(), L"Directory2.zip");
        std::wstring dest = Path::Combine(GetTestRootDir(), L"Directory.dest");

        CreateTestDirectory(
            src,
            L"MyFile",
            L"MySubDir",
            fileCount,
            subDirCount,
            subDirDepth);

        VerifyTestDirectoryExists(
            src,
            L"MyFile",
            L"MySubDir",
            fileCount,
            subDirCount,
            subDirDepth);

        VerifyTestDirectoryNotExists(dest);

        VerifyFileNotExists(zip);

        VerifyFileNotExists(zip2);

        auto error = Directory::CreateArchive(src, zip);
        expect(error.IsSuccess()) << Common::formatString("{0}", wformatString("CreateArchive failed: {0}", error).c_str()) << fatal;

        VerifyFileExists(zip);

        auto srcFile = File::open(zip);
        auto destFile = File::open(zip2, {FileMode::CreateNew, FileAccess::Write});
        expect(srcFile && destFile) << fatal;
        std::vector<std::byte> buffer(64 * 1024);
        for (;;)
        {
            auto count = srcFile->read(buffer);
            expect(count.has_value()) << fatal;
            if (*count == 0) { break; }
            expect(destFile->write_all(std::span(buffer).first(*count)).has_value()) << fatal;
        }
        expect(srcFile->close().has_value()) << fatal;
        expect(destFile->close().has_value()) << fatal;

        VerifyFileExists(zip2);

        error = Directory::ExtractArchive(zip2, dest);
        expect(error.IsSuccess()) << Common::formatString("{0}", wformatString("ExtractArchive failed: {0}", error).c_str()) << fatal;

        VerifyTestDirectoryExists(
            dest,
            L"MyFile",
            L"MySubDir",
            fileCount,
            subDirCount,
            subDirDepth);

        VerifyTestDirectoryExists(
            src,
            L"MyFile",
            L"MySubDir",
            fileCount,
            subDirCount,
            subDirDepth);
    }

    void Cases::ArchivePathsTest()
    {
        auto root = Path::GetFullPath(GetTestRootDir());
        auto source = Path::Combine(root, L"\u4e2d");
        auto archive = Path::Combine(root, L"\U0001f30d.sfpkg");
        auto target = Path::Combine(root, L"expanded");
        Directory::Create(source);
        expect(Directory::CreateArchive(source, archive).IsSuccess()) << fatal;
        expect(Directory::ExtractArchive(archive, target).IsSuccess()) << fatal;
        expect(std::filesystem::is_empty(FileAdapters::NativePath(target)));

        auto nested = Path::Combine(std::wstring(130, L'a'), std::wstring(130, L'b'));
        auto relative = Path::Combine(nested, L"\u4e2d\U0001f30d.bin");
        auto file = Path::Combine(source, relative);
        auto result = Path::Combine(target, relative);
        Directory::Create(Path::Combine(source, nested));
        Directory::Create(Path::Combine(target, nested));
        std::vector<std::byte> payload(128 * 1024 + 1, std::byte{0xab});
        payload.back() = std::byte{0};
        expect(File::write_file(file, payload).has_value()) << fatal;
        expect(File::Touch(result).IsSuccess()) << fatal;
        auto time = opensf::os::to_file_time(std::chrono::sys_days(std::chrono::year(2021)/1/1));
        std::filesystem::last_write_time(FileAdapters::NativePath(file), time);
        std::filesystem::last_write_time(FileAdapters::NativePath(Path::Combine(source, nested)), time);

        expect(Directory::CreateArchive(source, archive).IsSuccess()) << fatal;
        expect(Directory::ExtractArchive(archive, target).IsSuccess()) << fatal;
        expect(File::read_file(result) == payload);
        expect(std::filesystem::last_write_time(FileAdapters::NativePath(result)) == time);
        expect(std::filesystem::last_write_time(FileAdapters::NativePath(Path::Combine(target, nested))) == time);
    }

    void Cases::ArchiveFailureTest()
    {
        auto source = Path::Combine(GetTestRootDir(), L"source");
        auto archive = Path::Combine(GetTestRootDir(), L"broken.zip");
        auto target = Path::Combine(GetTestRootDir(), L"target");
        auto original = Directory::GetCurrentDirectory();
        auto error = Directory::CreateArchive(source, archive);
        expect(error.IsError(ErrorCodeValue::OperationFailed) && !error.Message.empty());
        expect(Directory::GetCurrentDirectory() == original);
        VerifyFileNotExists(archive);

        Directory::Create(source);
        std::string_view content = "archived contents";
        expect(File::write_file(Path::Combine(source, L"entry"), std::as_bytes(std::span(content))).has_value()) << fatal;
        expect(Directory::CreateArchive(source, archive).IsSuccess()) << fatal;
        auto bytes = File::read_text(archive);
        expect(bytes.has_value()) << fatal;

        // A checksum failure must not replace an existing file with partial output.
        auto corrupt = *bytes;
        auto central = corrupt.find("PK\001\002");
        expect(central != std::string::npos && central + 16 < corrupt.size()) << fatal;
        corrupt[14] ^= 1;
        corrupt[central + 16] ^= 1;
        Directory::Create(target);
        auto existing = Path::Combine(target, L"entry");
        expect(File::Touch(existing).IsSuccess()) << fatal;
        expect(File::write_file(archive, std::as_bytes(std::span(corrupt))).has_value()) << fatal;
        expect(Directory::ExtractArchive(archive, target).IsError(ErrorCodeValue::OperationFailed));
        expect(File::size(existing) == 0);
        expect(Directory::GetFiles(target).size() == 1);

        // Change the same-length name in both the local header and the central directory.
        for (auto pos = bytes->find("entry"); pos != std::string::npos; pos = bytes->find("entry", pos + 5))
        {
            bytes->replace(pos, 5, "..\\up");
        }
        expect(File::write_file(archive, std::as_bytes(std::span(*bytes))).has_value()) << fatal;
        expect(Directory::ExtractArchive(archive, target).IsError(ErrorCodeValue::OperationFailed));
        VerifyFileNotExists(Path::Combine(GetTestRootDir(), L"up"));
    }

    void Cases::DeleteTest()
    {
        Trace.WriteInfo(DirectoryTest::TestSource, "*** DeleteTest");

        // Replace non-existent destination

        auto testDir = Path::Combine(GetTestRootDir(), L"Directory.test");
        auto missingDir = Path::Combine(GetTestRootDir(), L"Directory.missing");

        int fileCount = 5;
        int subDirCount = 5;
        int subDirDepth = 3;

        CreateTestDirectory(
            testDir,
            L"MyFile",
            L"MySubDir",
            fileCount,
            subDirCount,
            subDirDepth);

        VerifyTestDirectoryExists(
            testDir,
            L"MyFile",
            L"MySubDir",
            fileCount,
            subDirCount,
            subDirDepth);

        VerifyTestDirectoryNotExists(missingDir);

        // Happy path
        auto error = Directory::Delete(testDir, true);
        expect(error.IsSuccess()) << Common::formatString("{0}", wformatString("Delete failed: {0}", error).c_str()) << fatal;

        error = Directory::Delete(missingDir, true);
        expect(error.ReadValue() == ErrorCodeValue::DirectoryNotFound) << Common::formatString("{0}", wformatString("Delete returned wrong ErrorCode: {0}, expected {1}", error, ErrorCodeValue::DirectoryNotFound).c_str()) << fatal;
    }

    void Cases::GetSubDirectoriesTest()
    {
        Trace.WriteInfo(DirectoryTest::TestSource, "*** GetSubDirectoriesTest");

        auto testDir = Path::Combine(GetTestRootDir(), L"Directory.test");

        int fileCount = 5;
        int subDirCount = 5;
        int subDirDepth = 3;

        CreateTestDirectory(
            testDir,
            L"MyFile",
            L"MySubDir",
            fileCount,
            subDirCount,
            subDirDepth);

        VerifyTestDirectoryExists(
            testDir,
            L"MyFile",
            L"MySubDir",
            fileCount,
            subDirCount,
            subDirDepth);

        std::vector<std::wstring> subDirectories = Directory::GetSubDirectories(testDir, wformatString("*{0}*", "MySubDir"), true, true);
        auto subDirectoryCount = subDirectories.size();
        expect(subDirectoryCount == subDirCount) << Common::formatString("{0}", wformatString("Number of subdirectories doesnot match. ExpecteCount:{0}, SubDirectoryCount:{1}", subDirectoryCount, subDirCount).c_str()) << fatal;

        std::vector<std::wstring> subDirectoryWithSinglePattern = Directory::GetSubDirectories(testDir, wformatString("*{0}", "MySubDir"), true, true);
        auto subDirectoryWithPatternCount = subDirectoryWithSinglePattern.size();
        expect(subDirectoryWithPatternCount == 0) << Common::formatString("{0}", wformatString("Number of subdirectories doesnot match. ExpecteCount:{0}, SubDirectoryCount:{1}", subDirectoryWithPatternCount, 0).c_str()) << fatal;

        std::vector<std::wstring> singleSubDirectory = Directory::GetSubDirectories(testDir, wformatString("*{0}*", "MySubDir1"), true, true);
        auto singleSubDirectoryCount = singleSubDirectory.size();
        expect(singleSubDirectoryCount == 1) << Common::formatString("{0}", wformatString("Number of subdirectories doesnot match. ExpecteCount:{0}, SubDirectoryCount:{1}", singleSubDirectoryCount, 1).c_str()) << fatal;

        std::vector<std::wstring> missingDirectory = Directory::GetSubDirectories(testDir, wformatString("*{0}*", "Foo"), true, true);
        auto missingDirectoryCount = missingDirectory.size();
        expect(missingDirectoryCount == 0) << Common::formatString("{0}", wformatString("Number of subdirectories doesnot match. ExpecteCount:{0}, SubDirectoryCount:{1}", missingDirectoryCount, 0).c_str()) << fatal;

        std::vector<std::wstring> singleSubDirectoryWithSinglePattern = Directory::GetSubDirectories(testDir, wformatString("*{0}", "MySubDir1"), true, true);
        auto singleSubDirectoryWithPatternCount = singleSubDirectoryWithSinglePattern.size();
        expect(singleSubDirectoryWithPatternCount == 1) << Common::formatString("{0}", wformatString("Number of subdirectories doesnot match. ExpecteCount:{0}, SubDirectoryCount:{1}", singleSubDirectoryWithPatternCount, 1).c_str()) << fatal;
    }

    void Cases::GetFilesInDirectoriesTest()
    {
        Trace.WriteInfo(DirectoryTest::TestSource, "*** GetFilesInDirectoriesTest");

        auto testDir = Path::Combine(GetTestRootDir(), L"Directory.test");

        int fileCount = 5;
        int subDirCount = 5;
        int subDirDepth = 3;

        CreateTestDirectory(
            testDir,
            L"MyFile",
            L"MySubDir",
            fileCount,
            subDirCount,
            subDirDepth,
            L".xml");

        VerifyTestDirectoryExists(
            testDir,
            L"MyFile",
            L"MySubDir",
            fileCount,
            subDirCount,
            subDirDepth,
            L".xml");

        CreateTestDirectory(
            testDir,
            L"MyFile1",
            L"MySubDir",
            1,
            0,
            0,
            L".txt");

        // There is only 1 txt file in top directory. Serach all subdirectories should return only 1 file.
        std::vector<std::wstring> topDirectoriesTxtFiles = Directory::GetFiles(testDir, L"*.txt", true, false);
        Trace.WriteInfo("GetFilesTest", " txtFiles ExpectedCount:{0}, SubDirectoryCount:{1}", 1, topDirectoriesTxtFiles.size());
        expect(1 == topDirectoriesTxtFiles.size()) << Common::formatString("{0}", wformatString("Number of files doesnot match. ExpecteCount:{0}, FilesCount:{1}", 1, topDirectoriesTxtFiles.size()).c_str()) << fatal;

        // Get the file with the absolute name in top directory
        std::vector<std::wstring> topDirectoriesXmlFile = Directory::GetFiles(testDir, L"MyFile0.xml", true, true);
        Trace.WriteInfo("GetFilesTest", " txtFiles ExpectedCount:{0}, SubDirectoryCount:{1}", 1, topDirectoriesXmlFile.size());
        expect(1 == topDirectoriesXmlFile.size()) << Common::formatString("{0}", wformatString("Number of files doesnot match. ExpecteCount:{0}, FilesCount:{1}", 1, topDirectoriesXmlFile.size()).c_str()) << fatal;

        // All the subdirectories have xml files. Serach to top directory should result in only top directory files.
        std::vector<std::wstring> subDirectoriesFiles = Directory::GetFiles(testDir, L"*.xml", true, true);
        Trace.WriteInfo("GetFilesTest", "xmlFiles ExpectedCount:{0}, SubDirectoryCount:{1}", fileCount, subDirectoriesFiles.size());
        expect(fileCount == subDirectoriesFiles.size()) << Common::formatString("{0}", wformatString("Number of files doesnot match. ExpecteCount:{0}, FilesCount:{1}", fileCount, subDirectoriesFiles.size()).c_str()) << fatal;
    }

    void Cases::ReplaceDirectoryTest()
    {
        auto source = Path::Combine(GetTestRootDir(), L"\u4e2d\U0001f30d");
        auto target = Path::Combine(GetTestRootDir(), L"target");
        auto oldFile = Path::Combine(target, L"old");
        auto newFile = Path::Combine(target, L"new");
        Directory::Create(source);
        Directory::Create(target);
        expect(File::Touch(Path::Combine(source, L"new")).IsSuccess()) << fatal;
        expect(File::Touch(oldFile).IsSuccess()) << fatal;
        expect(Directory::try_exists(source) == true);
        expect(Directory::try_exists(oldFile) == false);
        expect(Directory::last_write_time(source).has_value());
        expect(!Directory::Rename(source, target).IsSuccess());
        expect(!Directory::Rename(Path::Combine(source, L"missing"), target, true).IsSuccess());
        expect(File::Exists(oldFile) && Directory::Exists(source));
        expect(Directory::Rename(source, target, true).IsSuccess()) << fatal;
        expect(!Directory::Exists(source) && File::Exists(newFile) && !File::Exists(oldFile));
        expect(!Directory::Delete(target, false).IsSuccess());
        expect(File::SetAttributes(newFile, FileAttributes::ReadOnly).IsSuccess()) << fatal;
        expect(Directory::Delete(target, true, true).IsSuccess());
        expect(!Directory::Exists(target));
    }

    static const boost::ut::suite<"DirectoryTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "DirectoryTestSuite/ArchiveTest"_test = [] { Cases().ArchiveTest(); };
        "DirectoryTestSuite/ArchivePathsTest"_test = [] { Cases().ArchivePathsTest(); };
        "DirectoryTestSuite/ArchiveFailureTest"_test = [] { Cases().ArchiveFailureTest(); };
        "DirectoryTestSuite/DeleteTest"_test = [] { Cases().DeleteTest(); };
        "DirectoryTestSuite/GetSubDirectoriesTest"_test = [] { Cases().GetSubDirectoriesTest(); };
        "DirectoryTestSuite/GetFilesInDirectoriesTest"_test = [] { Cases().GetFilesInDirectoriesTest(); };
        "DirectoryTestSuite/ReplaceDirectoryTest"_test = [] { Cases().ReplaceDirectoryTest(); };
    };
    }

    void DirectoryTest::CreateTestDirectory(
        std::wstring const & rootDirName,
        std::wstring const & fileNamePrefix,
        std::wstring const & subDirPrefix,
        int fileCount,
        int subDirCount,
        int dirDepth,
        std::wstring const & fileExt)
    {
        if (!Directory::Exists(rootDirName))
        {
            Directory::Create(rootDirName);
        }

        if (dirDepth < 0) { return; }

        for (int fx=0; fx<fileCount; ++fx)
        {
            auto fileName = Path::Combine(rootDirName, wformatString("{0}{1}{2}", fileNamePrefix, fx, fileExt));

            auto file = File::open(fileName, {FileMode::OpenOrCreate, FileAccess::Write});
            expect(file.has_value()) << fatal;
            expect(file->write_all(std::as_bytes(std::span(fileName))).has_value()) << fatal;
            expect(file->flush().has_value()) << fatal;
        }

        for (int dx=0; dx<subDirCount; ++dx)
        {
            auto subDirName = Path::Combine(rootDirName, wformatString("{0}{1}", subDirPrefix, dx));

            CreateTestDirectory(
                subDirName,
                fileNamePrefix,
                subDirPrefix,
                fileCount,
                subDirCount,
                dirDepth - 1,
                fileExt);
        }
    }
    
    void DirectoryTest::VerifyTestDirectoryExists(
        std::wstring const & rootDirName,
        std::wstring const & fileNamePrefix,
        std::wstring const & subDirPrefix,
        int fileCount,
        int subDirCount,
        int dirDepth,
        std::wstring const & fileExt)
    {
        bool exists = Directory::Exists(rootDirName);

        expect(exists) << Common::formatString("Directory {0} exists={1}", rootDirName, exists) << fatal;

        if (dirDepth < 0) { return; }

        for (int fx=0; fx<fileCount; ++fx)
        {
            auto fileName = Path::Combine(rootDirName, wformatString("{0}{1}{2}", fileNamePrefix, fx, fileExt));

            exists = File::Exists(fileName);

            expect(exists) << Common::formatString("File {0} exists={1}", fileName, exists) << fatal;
        }

        for (int dx=0; dx<subDirCount; ++dx)
        {
            auto subDirName = Path::Combine(rootDirName, wformatString("{0}{1}", subDirPrefix, dx));

            VerifyTestDirectoryExists(
                subDirName,
                fileNamePrefix,
                subDirPrefix,
                fileCount,
                subDirCount,
                dirDepth - 1,
                fileExt);
        }
    }

    void DirectoryTest::VerifyTestDirectoryNotExists(
        std::wstring const & rootDirName)
    {
        bool exists = Directory::Exists(rootDirName);

        expect(!exists) << Common::formatString("Directory {0} exists={1}", rootDirName, exists) << fatal;
    }

    void DirectoryTest::VerifyFileExists(
        std::wstring const & fileName)
    {
        bool exists = File::Exists(fileName);

        expect(exists) << Common::formatString("File {0} exists={1}", fileName, exists) << fatal;
    }

    void DirectoryTest::VerifyFileNotExists(
        std::wstring const & fileName)
    {
        bool exists = File::Exists(fileName);

        expect(!exists) << Common::formatString("File {0} exists={1}", fileName, exists) << fatal;
    }

    std::wstring DirectoryTest::GetTestRootDir()
    {
        return wformatString("{0}", TestRootDir);
    }

    bool DirectoryTest::MethodSetup()
    {
        Config cfg;

        if (Directory::Exists(GetTestRootDir()))
        {
            Directory::Delete(GetTestRootDir(), true);
        }

        Directory::Create(GetTestRootDir());

        return true;
    }

    bool DirectoryTest::MethodCleanup()
    {
        if (Directory::Exists(GetTestRootDir()))
        {
            Directory::Delete(GetTestRootDir(), true);
        }

        return true;
    }
}
