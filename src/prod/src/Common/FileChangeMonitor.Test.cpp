// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FileChangeMonitor.h"
#include <cstdint>
#include "Common/WaitHandle.h"
#include <ktl.h>
#include "Common/Atomics.h"
#include "Common/CommonConfig.h"
#include "Common/ComponentRoot.h"
#include "Common/Directory.h"
#include "Common/File.h"
#include "Common/Guid.h"
#include "Common/macro.h"
#include "Common/OperationFlags.h"
#include "Common/Path.h"
#include "Common/TimeSpan.h"

import std;
import boost.ut;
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

class FileChangeMonitorTest
{
protected:
    bool SetupTestCase(int count);
    bool CleanupTestCase();

    class TestContext;
    typedef std::shared_ptr<TestContext> TestContextSPtr;
    
    std::wstring ReadFromFile(std::wstring const & filepath);
    void WriteToFile(std::wstring const & filepath, std::wstring const & filetext);
    void TouchFile(std::wstring const &, int round);
    void VerifyNotificationCount(std::int32_t expectedNotificationCount, TimeSpan waitTimeMax);
    
    std::vector<TestContextSPtr> contexts_;

    std::wstring testCaseFolder_;
    std::wstring testFilePath_;

    static std::wstring TestDirectoryName;
    static std::wstring TestFileName;
    static std::wstring TestFileContents;
};

class FileChangeMonitorTest::TestContext
    : public ComponentRoot
{
    DENY_COPY(TestContext)

public:
    TestContext()
        : ComponentRoot(),
        changeMonitor_(),
    changeNotificationCount_(0),
    readyToProcessFileChange_(false)
    {
    }

    virtual ~TestContext()
    {
    }

public:
    void OnChange(FileChangeMonitor2SPtr const & monitor);

public:
    std::shared_ptr<FileChangeMonitor2> changeMonitor_;
    Common::atomic_long changeNotificationCount_;
    AutoResetEvent readyToProcessFileChange_;
};

std::wstring FileChangeMonitorTest::TestDirectoryName = L"FileChangeMonitorTest.Data";
std::wstring FileChangeMonitorTest::TestFileName = L"MonitoredFile.txt";
std::wstring FileChangeMonitorTest::TestFileContents = L".";

Common::StringLiteral const TraceType("FileChangeMonitor");
namespace FileChangeMonitor
{
struct Cases : FileChangeMonitorTest
{
    void FileChangeMonitorTest1();
    void FileChangeMonitorTest2();
    void FileChangeMonitorTest3();
};

void Cases::FileChangeMonitorTest1()
{
    Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
    expect(SetupTestCase(1)) << fatal;
    KFinally([this] { expect(CleanupTestCase()) << fatal; });

    TouchFile(testFilePath_, 1);
    this->VerifyNotificationCount(1, TimeSpan::FromSeconds(30));

    Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
}

void Cases::FileChangeMonitorTest2()
{
    Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
    expect(SetupTestCase(1)) << fatal;
    KFinally([this] { expect(CleanupTestCase()) << fatal; });

    auto const round = 50;
    for(int i = 1; i <= round; i++)
    {
        TouchFile(testFilePath_, i);
    }

    this->VerifyNotificationCount(round, TimeSpan::FromSeconds(30));
    Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
}

void Cases::FileChangeMonitorTest3()
{
    Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
    expect(SetupTestCase(12)) << fatal;
    KFinally([this] { expect(CleanupTestCase()) << fatal; });

    static const int round = 3;
    for(int i = 1; i <= round; i++)
    {
        TouchFile(testFilePath_, i);
    }

    this->VerifyNotificationCount(round, TimeSpan::FromSeconds(30));
    Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
}

static const boost::ut::suite<"FileChangeMonitor"> tests = []
{
    using boost::ut::operator""_test;
    "FileChangeMonitor/FileChangeMonitorTest1"_test = [] { Cases().FileChangeMonitorTest1(); };
    "FileChangeMonitor/FileChangeMonitorTest2"_test = [] { Cases().FileChangeMonitorTest2(); };
    "FileChangeMonitor/FileChangeMonitorTest3"_test = [] { Cases().FileChangeMonitorTest3(); };
};
}

bool FileChangeMonitorTest::SetupTestCase(int count)
{
    CommonConfig::GetConfig();

    testCaseFolder_ = Path::Combine(TestDirectoryName, Guid::NewGuid().ToString());
    Trace.WriteInfo(TraceType, "creating test folder {0}", testCaseFolder_);
    auto error = Directory::Create2(testCaseFolder_);
    if (!error.IsSuccess()) 
    {
        FAIL_TEST("Failed to create test directory {0}: {1}", testCaseFolder_, error);
    }

    testFilePath_ = Path::Combine(testCaseFolder_, TestFileName);
    FileChangeMonitorTest::WriteToFile(testFilePath_, TestFileContents);

    for (int i = 0; i < count; ++i)
    {
        TestContextSPtr context = std::make_shared<TestContext>();
        context->changeNotificationCount_.store(0);
        context->changeMonitor_ = FileChangeMonitor2::Create(testFilePath_);
        error = context->changeMonitor_->Open([context](FileChangeMonitor2SPtr const & monitor){ context->OnChange(monitor);} );

        if (!error.IsSuccess()) 
        {
            if (context->changeMonitor_->GetState() == FileChangeMonitor2::Failed)
            {
                context->changeMonitor_->Abort();
            }

            FAIL_TEST("Failed to open FileChangeMonitor for file {0}. ErrorCode={1}", testFilePath_, error);
        }

        context->readyToProcessFileChange_.Set();
        contexts_.emplace_back(std::move(context));
    }

    return true;
}

bool FileChangeMonitorTest::CleanupTestCase()
{
    for (auto const & context : contexts_)
    {
        if (context->changeMonitor_)
        {
            context->changeMonitor_->Abort();
            context->changeMonitor_.reset();
        }
    }

    contexts_.clear();
    return true;
}

void FileChangeMonitorTest::WriteToFile(std::wstring const & filePath, std::wstring const & fileText)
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

std::wstring FileChangeMonitorTest::ReadFromFile(std::wstring const & filePath)
{
    File file;
    auto error = file.TryOpen(filePath, FileMode::Open, FileAccess::Read);
    if (!error.IsSuccess())
    {
        FAIL_TEST("Failed to open '{0}' due to {1}", filePath, error);
    }

    int fileSize = static_cast<int>(file.size()+1); //+1 for string terminator
    std::vector<wchar_t> buffer(fileSize);
    int readCount = file.TryRead(buffer.data(), fileSize);
    if (!error.IsSuccess())
    {
        FAIL_TEST("Failed read file '{0}': size = {1} read = {2}", filePath, fileSize, readCount);
    }
    
    file.Close();

    return std::wstring(buffer.data());
}

void FileChangeMonitorTest::TouchFile(std::wstring const & filePath, int round)
{
    std::wstring fileContents = FileChangeMonitorTest::ReadFromFile(filePath);
    std::this_thread::sleep_for(std::chrono::milliseconds(30)); // NTFS last write time has a resolution greater than 1 millisecond

    for(auto const & context : contexts_)
    {
        // Need to wait for the previous change to be processed, otherwise we may lose some changes. Our current
        // FileChangeMonitor implementation filters out "old" changes by keeping track of "last write time". A change
        // will be lost if a new change happens before the current one is processed.
        if (!context->readyToProcessFileChange_.WaitOne(TimeSpan::FromSeconds(60)))
        {
            expect(false) << "readyToProcessFileChange_.WaitOne() returned false" << fatal;
        }

        FileChangeMonitorTest::WriteToFile(filePath, fileContents);
        Trace.WriteInfo(
            TraceType, 
            "Touched file '{0}', round = {1}, change notification received = {2}", 
            filePath, 
            round, 
            context->changeNotificationCount_.load());
    }
}
void FileChangeMonitorTest::VerifyNotificationCount(std::int32_t expectedNotificationCount, TimeSpan waitTimeMax)
{
    TimeSpan waitTime = TimeSpan::Zero;
    TimeSpan retryDelay = TimeSpan::FromMilliseconds(300);

    for(auto const & context : contexts_)
    {
        for(;;)
        {
            auto const currentNotificationCount = context->changeNotificationCount_.load();
			Trace.WriteInfo(
				TraceType,
				"currentNotificationCount = {0}, expected = {1}",
				currentNotificationCount,
				expectedNotificationCount);

            if (currentNotificationCount >= expectedNotificationCount) // todo, figure out how to eliminate ">" and use "=="
            {
                break;
            }

            waitTime = waitTime + retryDelay;
            if (waitTime > waitTimeMax)
            {
                FAIL_TEST(
                    "Notification counts do not match. Expected={0}, Actual={1}", 
                    expectedNotificationCount, 
                    currentNotificationCount);
            }
            else
            {
                Trace.WriteInfo(
                    TraceType,
                    "Sleep to wait for more change notifications: current = {0}, expected = {1}",
                    currentNotificationCount, expectedNotificationCount);

                std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<std::uint32_t>(retryDelay.TotalMilliseconds())));
            }
        }
    }
}

void FileChangeMonitorTest::TestContext::OnChange(FileChangeMonitor2SPtr const &)
{
    this->changeNotificationCount_++;
    this->readyToProcessFileChange_.Set();
}
