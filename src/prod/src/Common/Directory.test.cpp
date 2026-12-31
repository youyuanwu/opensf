// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Directory.h"
#include <stddef.h>
#include <sys/types.h>
#include "Common/Config.h"
#include "Common/ErrorCodeValue.h"
#include "Common/File.h"
#include "Common/Path.h"
#include "Common/StringLiteral.h"
#include "Common/Win32Types.h"

#if defined(PLATFORM_UNIX)
#include "Common/File.Linux.h"
#include <sys/stat.h>
#endif

import std;
import boost.ut;
import opensf.common.tracing;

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
        void DeleteTest();
        void GetSubDirectoriesTest();
        void GetFilesInDirectoriesTest();
        void DirectoryPermissionsTest();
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

        File srcFile;
        error = srcFile.TryOpen(zip, FileMode::Open, FileAccess::Read, FileShare::None, FileAttributes::Normal);
        expect(error.IsSuccess()) << Common::formatString("{0}", wformatString("TryOpen {0} failed: {1}", zip, error).c_str()) << fatal;

        File destFile;
        error = destFile.TryOpen(zip2, FileMode::CreateNew, FileAccess::Write, FileShare::None, FileAttributes::Normal);
        expect(error.IsSuccess()) << Common::formatString("{0}", wformatString("TryOpen {0} failed: {1}", zip2, error).c_str()) << fatal;

        std::size_t bufferSize = 64 * 1024;
        std::vector<std::byte> buffer;
        buffer.resize(bufferSize);

        Win32ULong bytesRead = 0;
        Win32ULong totalBytesRead = 0;

        do
        {
            error = srcFile.TryRead2(buffer.data(), static_cast<int>(buffer.size()), bytesRead);
            expect(error.IsSuccess()) << Common::formatString("{0}", wformatString("TryRead2 failed: {0}", error).c_str()) << fatal;

            if (error.IsSuccess() && bytesRead > 0)
            {
                totalBytesRead += bytesRead;

                Trace.WriteInfo("ArchiveTest", "Read {0} bytes: total={1}", bytesRead, totalBytesRead);

                Win32ULong bytesWritten;
                error = destFile.TryWrite2(buffer.data(), bytesRead, bytesWritten);
                expect(error.IsSuccess() && bytesWritten == bytesRead) << Common::formatString("{0}", wformatString("TryRead2 failed: {0} read={1} written={2}", error, bytesRead, bytesWritten).c_str()) << fatal;
            }
            else
            {
                Trace.WriteInfo("ArchiveTest", "Read failed bytes: error={0} read={1} total={2}", error, bytesRead, totalBytesRead);
            }

        } while (bytesRead > 0);

        error = srcFile.Close2();
        expect(error.IsSuccess()) << Common::formatString("{0}", wformatString("Close2 {0} failed: {1}", zip, error).c_str()) << fatal;

        error = destFile.Close2();
        expect(error.IsSuccess()) << Common::formatString("{0}", wformatString("Close2 {0} failed: {1}", zip2, error).c_str()) << fatal;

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

#if defined(PLATFORM_UNIX)
    void Cases::DirectoryPermissionsTest()
    {
        Trace.WriteInfo(DirectoryTest::TestSource, "*** DirectoryPermissionsTest");

        auto testDir = Path::Combine(GetTestRootDir(), L"Directory.test");

        int fileCount = 1;
        int subDirCount = 1;
        int subDirDepth = 0;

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

        std::string pathA = FileNormalizePath(Path::ConvertToNtPath(testDir).c_str());
        struct stat stat_data;
        expect(stat(pathA.c_str(), &stat_data) == 0) << Common::formatString("{0}", wformatString("Unable to retreive the stat for the directory").c_str()) << fatal;
        // Directory::Create requests 0777; the process umask determines the actual mode.
        mode_t mask = umask(0777);
        umask(mask);
        expect((stat_data.st_mode & 0777) == (0777 & ~mask)) << fatal;

        auto path = Path::Combine(Directory::GetCurrentDirectory(), testDir);
        expect(Directory::Exists(path)) << "Directory doesn;t exist" << fatal;
        auto error = File::AllowAccessToAll(path);
        Trace.WriteInfo("DirectoryPermissionsTest", "SetAttributes for {0} completed with {1}", testDir, error);
        expect(error.IsSuccess()) << Common::formatString("{0}", wformatString("Unable to set permissions for the directory {0}", testDir).c_str()) << fatal;
        struct stat stat_data_1;
        expect(stat(pathA.c_str(), &stat_data_1) == 0) << Common::formatString("{0}", wformatString("Unable to retreive the stat for the directory").c_str()) << fatal;
        int mode1 = stat_data_1.st_mode;
        // Permission should be 777
        expect(mode1 & S_IRUSR) << "User reda permission not set" << fatal;
        expect(mode1 & S_IWUSR) << "User write permission not set" << fatal;
        expect(mode1 & S_IXUSR) << "User execute permission not set" << fatal;
        expect(mode1 & S_IRGRP) << "Group read permission not set" << fatal;
        expect(mode1 & S_IXGRP) << "Group execute permission not set" << fatal;
        expect(mode1 & S_IWGRP) << "Group write permission not set" << fatal;
        expect(mode1 & S_IROTH) << "Others read permission not set" << fatal;
        expect(mode1 & S_IXOTH) << "Others read permission not set" << fatal;
        expect(mode1 & S_IWOTH) << "Others write permission not set" << fatal;
    }
#endif

    static const boost::ut::suite<"DirectoryTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "DirectoryTestSuite/ArchiveTest"_test = [] { Cases().ArchiveTest(); };
        "DirectoryTestSuite/DeleteTest"_test = [] { Cases().DeleteTest(); };
        "DirectoryTestSuite/GetSubDirectoriesTest"_test = [] { Cases().GetSubDirectoriesTest(); };
        "DirectoryTestSuite/GetFilesInDirectoriesTest"_test = [] { Cases().GetFilesInDirectoriesTest(); };
#if defined(PLATFORM_UNIX)
        "DirectoryTestSuite/DirectoryPermissionsTest"_test = [] { Cases().DirectoryPermissionsTest(); };
#endif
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

            File file;
            auto error = file.TryOpen(fileName, FileMode::OpenOrCreate, FileAccess::Write);
            expect(error.IsSuccess()) << Common::formatString("TryOpen({0}) error={1}", fileName, error) << fatal;

            file.Write(
                reinterpret_cast<const void*>(fileName.c_str()), 
                static_cast<int>(fileName.size() * sizeof(wchar_t)));
            file.Flush();
            file.Close();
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
