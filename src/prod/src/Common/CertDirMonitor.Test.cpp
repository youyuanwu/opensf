// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "Common/CertDirMonitor.Linux.h"
#include "Common/Directory.h"
#include "Common/ErrorCode.h"
#include "Common/File.h"
#include "Common/Guid.h"
#include "Common/OperationFlags.h"
#include "Common/Path.h"
#include <sys/stat.h>

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;

#define FAIL_TEST( fmt, ...) \
    { \
        std::wstring tmp; \
        StringWriter writer(tmp); \
        writer.Write(fmt, __VA_ARGS__); \
        Trace.WriteError(TraceType, "{0}", tmp); \
        expect(false) << Common::formatString("{0}", tmp.c_str()) << fatal; \
    } \

class CertDirMonitorTest
{
protected:
    bool SetupTestCase();
    bool CleanupTestCase();
    void WriteToFile(std::wstring const & filepath, std::wstring const & filetext);

    std::wstring testCaseFolder_;
    std::wstring testSrcPath_;
    std::wstring testDestPath_;

    static std::wstring TestDirectoryName;
    static std::wstring TestSrcDirectoryName;
    static std::wstring TestDestDirectoryName;
    static std::wstring TestFileContents;
};

std::wstring CertDirMonitorTest::TestDirectoryName = L"CertDirMonitorTest.Data";
std::wstring CertDirMonitorTest::TestSrcDirectoryName = L"waagent";
std::wstring CertDirMonitorTest::TestDestDirectoryName = L"waagent_mirror";

Common::StringLiteral const TraceType("CertDirMonitorSuite");
namespace CertDirMonitorSuite
{
struct Cases : CertDirMonitorTest
{
    void CertMonitorTest1();
};

void Cases::CertMonitorTest1()
{
    Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
    expect(SetupTestCase()) << fatal;
    KFinally([this] { expect(CleanupTestCase()) << fatal; });

    CertDirMonitor &monitor = CertDirMonitor::GetSingleton();

    int i = 0;

    // prepare pre-existing files
    std::wstring preExistsFileNameBase = L"preExists";
    std::wstring preExistsFileContent = L"preExists Cert Content";
    for (i = 0; i < CertDirMonitor::NrCertFileExts; i++)
    {
        std::wstring preFilePath = Path::Combine(testSrcPath_, preExistsFileNameBase + L"." + CertDirMonitor::CertFileExtsW[i]);
        WriteToFile(preFilePath, preExistsFileContent);
    }

    // start monitoring
    ErrorCode error = monitor.StartWatch(StringUtility::Utf16ToUtf8(testSrcPath_), StringUtility::Utf16ToUtf8(testDestPath_));
    if (!error.IsSuccess())
    {
        FAIL_TEST("CertDirMonitor StartWatch Failed with error {0}. Directories: '{1}' to '{}'", error, testSrcPath_, testDestPath_);
    }

    // verify the copying of pre-existing files
    for (i = 0; i < CertDirMonitor::NrCertFileExts; i++)
    {
        std::wstring preFilePath = Path::Combine(testDestPath_, preExistsFileNameBase + L"." + CertDirMonitor::CertFileExtsW[i]);
        if (!File::Exists(preFilePath))
        {
            FAIL_TEST("verification failed: CertDirMonitor copying of pre-existing file {0}", preFilePath);
        }
    }

    // put in some new files
    std::wstring newFileNameBase = L"onWatch";
    std::wstring newFileContent = L"onWatch Cert Content";

    for (i = 0; i < CertDirMonitor::NrCertFileExts; i++)
    {
        std::wstring newFilePath = Path::Combine(testSrcPath_, newFileNameBase + L"." + CertDirMonitor::CertFileExtsW[i]);
        WriteToFile(newFilePath, newFileContent);
    }

    // add some noise on non-cert files, sub folders
    std::wstring noiseFileNameBase = L"noise";
    std::wstring noiseFileContent = L"noise Cert Content";
    std::wstring noiseDirPath = Path::Combine(testSrcPath_, Guid::NewGuid().ToString());
    std::wstring noiseFilePath = Path::Combine(noiseDirPath, noiseFileNameBase + L"." + CertDirMonitor::CertFileExtsW[0]);
    Directory::Create(noiseDirPath);
    WriteToFile(noiseFilePath, noiseFileContent);

    std::wstring noiseDirectFilePath = Path::Combine(testSrcPath_, Guid::NewGuid().ToString() + L".noise");
    WriteToFile(noiseDirectFilePath, noiseFileContent);

    // give it some time
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // verify
    for (i = 0; i < CertDirMonitor::NrCertFileExts; i++)
    {
        std::wstring newFilePath = Path::Combine(testDestPath_, newFileNameBase + L"." + CertDirMonitor::CertFileExtsW[i]);
        if (!File::Exists(newFilePath))
        {
            FAIL_TEST("verification failed: CertDirMonitor syncing of new file {0}", newFilePath);
        }
        struct stat newFileStat;
        std::string newFilePathA = StringUtility::Utf16ToUtf8(newFilePath);
        if (stat(newFilePathA.c_str(), &newFileStat) || (newFileStat.st_mode & (S_IWOTH))) {
            FAIL_TEST("verification failed: CertDirMonitor syncing of new file with mode check of {0}", newFilePath);
        }
    }

    // delete new files
    for (i = 0; i < CertDirMonitor::NrCertFileExts; i++)
    {
        std::wstring newFilePath = Path::Combine(testSrcPath_, newFileNameBase + L"." + CertDirMonitor::CertFileExtsW[i]);
        File::Delete(newFilePath);
    }

    std::this_thread::sleep_for(std::chrono::seconds(1));

    // verify
    for (i = 0; i < CertDirMonitor::NrCertFileExts; i++)
    {
        std::wstring newFilePath = Path::Combine(testDestPath_, newFileNameBase + L"." + CertDirMonitor::CertFileExtsW[i]);
        if (File::Exists(newFilePath))
        {
            FAIL_TEST("verification failed: CertDirMonitor syncing of deleted file {0}", newFilePath);
        }
    }

    Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
}

static const boost::ut::suite<"CertDirMonitorSuite"> tests = []
{
    using boost::ut::operator""_test;
    "CertDirMonitorSuite/CertMonitorTest1"_test = [] { Cases().CertMonitorTest1(); };
};
}

bool CertDirMonitorTest::SetupTestCase()
{
    testCaseFolder_ = Path::Combine(TestDirectoryName, Guid::NewGuid().ToString());
    Trace.WriteInfo(TraceType, "creating test folder {0}", testCaseFolder_);
    auto error = Directory::Create2(testCaseFolder_);
    if (!error.IsSuccess())
    {
        FAIL_TEST("Failed to create test directory {0}: {1}", testCaseFolder_, error);
    }

    testSrcPath_ = Path::Combine(testCaseFolder_, TestSrcDirectoryName);
    error = Directory::Create2(testSrcPath_);
    if (!error.IsSuccess())
    {
        FAIL_TEST("Failed to create test src directory {0}: {1}", testSrcPath_, error);
    }

    testDestPath_ = Path::Combine(testCaseFolder_, TestDestDirectoryName);
    return true;
}

bool CertDirMonitorTest::CleanupTestCase()
{
    return true;
}

void CertDirMonitorTest::WriteToFile(std::wstring const & filePath, std::wstring const & fileText)
{
    std::wstring directoryName = Path::GetDirectoryName(filePath);
    std::wstring tempFileName = Guid::NewGuid().ToString();
    std::wstring tempFilePath = Path::Combine(directoryName, tempFileName);

    File file;
    auto error = file.TryOpen(tempFilePath, FileMode::Create, FileAccess::Write, FileShare::ReadWrite);
    if (!error.IsSuccess())
    {
        File::Delete(tempFilePath, Common::NOTHROW());
        FAIL_TEST("Failed to open '{0}' due to {1}", filePath, error);
    }


    int size = static_cast<int>(fileText.length() * sizeof(wchar_t));
    int written = file.TryWrite((void*)fileText.c_str(), size);
    if (!error.IsSuccess())
    {
        File::Delete(tempFilePath, Common::NOTHROW());
        FAIL_TEST("Failed write file '{0}': size = {1} written = {2}", filePath, size, written);
    }

    file.Flush();
    file.Close();

    File::Copy(tempFilePath, filePath, true);
    File::Delete(tempFilePath, Common::NOTHROW());
}
