// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/CachedFile.h"
#include "Common/CommonConfig.h"
#include "Common/Directory.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/File.h"
#include "Common/Guid.h"
#include "Common/OperationFlags.h"
#include "Common/Path.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"
#include "Common/Win32Types.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;


const StringLiteral TraceType("CachedFileTest");

#define THREADCOUNT 10

#define FAIL_TEST( fmt, ...) \
    { \
        std::wstring tmp; \
        StringWriter writer(tmp); \
        writer.Write(fmt, __VA_ARGS__); \
        Trace.WriteError(TraceType, "{0}", tmp); \
        expect(false) << Common::formatString("{0}", tmp.c_str()) << fatal; \
    } \

#define LOG_INFO( fmt, ...) \
    { \
        std::wstring tmp; \
        StringWriter writer(tmp); \
        writer.Write(fmt, __VA_ARGS__); \
        Trace.WriteInfo(TraceType, "{0}", tmp); \
    } \

class CachedFileTest
{
protected:
    CachedFileTest() { expect(SetupTestCase()) << fatal; }
    ~CachedFileTest() { expect(CleanupTestCase()) << fatal; }

    bool SetupTestCase();
    bool CleanupTestCase();

    // TEST_METHOD(CachedFileTest2);  /* Checks the consistency of reader's data with one writer and multiple readers */

    friend class CachedFile;
    Common::ErrorCode ReadFromCache(std::wstring & );
    Common::ErrorCode WriteToFile(std::wstring const & filepath, std::wstring const & filetext);
    void VerifyContent(std::wstring const &, TimeSpan const &);
    
    CachedFileSPtr cachedFile_;
    std::wstring expectedFileContent_;

    static std::wstring TestDirectoryName;
    static std::wstring TestFileName;
    static std::wstring TestFileContents;
};

std::wstring CachedFileTest::TestDirectoryName = L"CachedFileTest.Data";
std::wstring CachedFileTest::TestFileName = L"CachedFile.txt";
std::wstring CachedFileTest::TestFileContents = L"This is a Cached file.";


namespace CachedFileTestSuite
{
struct Cases : CachedFileTest
{
    void CachedFileTest1();
};

void Cases::CachedFileTest1()
{
    std::wstring testFilePath = Path::Combine(TestDirectoryName, TestFileName);
    std::wstring expectedContent = TestFileContents;
   
    VerifyContent(expectedContent, TimeSpan::FromSeconds(30));

    // Write Multiple times.
    int writeCount = 10;
    for(int i = 0; i < writeCount; ++i)
    {
        expectedContent.append(TestFileContents);
        WriteToFile(testFilePath,expectedContent);
    }

    VerifyContent(expectedContent, TimeSpan::FromSeconds(30));
}

static const boost::ut::suite<"CachedFileTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    "CachedFileTestSuite/CachedFileTest1"_test = [] { Cases().CachedFileTest1(); };
};
}

bool CachedFileTest::SetupTestCase()
{
    CommonConfig::GetConfig();

    if (Directory::Exists(TestDirectoryName))
    {
        auto error = Directory::Delete(TestDirectoryName, true);
        if (!error.IsSuccess()) 
        {
            FAIL_TEST("Failed to delete test directory {0} with error {1}", TestDirectoryName, error.ReadValue()); 
            return false;
        }
    }

    auto error = Directory::Create2(TestDirectoryName);
    if (!error.IsSuccess()) 
    {
        FAIL_TEST("Failed to create test directory {0} with error {1}", TestDirectoryName, error.ReadValue());
        return false;
    }
    
    std::wstring filePath = Path::Combine(TestDirectoryName, TestFileName);
    CachedFileTest::WriteToFile(filePath, TestFileContents);

    error = CachedFile::Create(filePath,
            [] (/* [in] */ std::wstring const & filePath, /* [out] */ std::wstring & content)
        {
            ErrorCode error(ErrorCodeValue::Success);
            File file;
            // Open the file with sharing mode as None so that no one write into it while the read is in progress.
            error = file.TryOpen(filePath, FileMode::Open, FileAccess::Read, FileShare::None);
            if(!error.IsSuccess())
            {
                return error;
            }
    
            int fileSize = static_cast<int>(file.size());
            std::vector<wchar_t> buffer(fileSize);
            Win32ULong bytesRead;
            error = file.TryRead2(reinterpret_cast<void*>(buffer.data()), fileSize, bytesRead);

            file.Close();

            if (!error.IsSuccess())
            {
                return error;
            }

            content = std::wstring(buffer.data());
            return error;
        },
        cachedFile_);

    if(!error.IsSuccess())
    {
        FAIL_TEST("Failed to initialize cached file, Error {0}", error.ReadValue());
        return false;
    }

    return true;
}
bool CachedFileTest::CleanupTestCase()
{
    this->cachedFile_ = nullptr;
    return true;
}
ErrorCode CachedFileTest::WriteToFile(std::wstring const & filePath, std::wstring const & fileText)
{
    std::wstring directoryName = Path::GetDirectoryName(filePath);
    std::wstring tempFileName = Guid::NewGuid().ToString();
    std::wstring tempFilePath = Path::Combine(directoryName, tempFileName);
    int currentRetryCount = 0;
    int maxRetryCount = 10;
    ErrorCode error  = ErrorCodeValue::Success;

    do
    {
        if(currentRetryCount)
        {
            LOG_INFO("CachedFileTest::WriteToFile | RetryCount:{0} , Sleeping..", currentRetryCount);
            // Sleep for 10 seconds 
            std::this_thread::sleep_for(std::chrono::seconds(10));
        }
        File file;
        error = file.TryOpen(tempFilePath, FileMode::Create, FileAccess::Write, FileShare::ReadWrite);
        if (error.IsSuccess())
        {
            int size = static_cast<int>(fileText.length()) * 2;
            int written = file.TryWrite((void*)fileText.c_str(), size);
            if (error.IsSuccess())
            {
                written;
                file.Flush();
                file.Close();

                File::Copy(tempFilePath, filePath, true);
                File::Delete(tempFilePath, Common::NOTHROW());
            }
            else
            {
                File::Delete(tempFilePath, Common::NOTHROW());
                
            }
        }
        else
        {
            File::Delete(tempFilePath, Common::NOTHROW());
        }    
    } while(error.ReadValue() == ErrorCodeValue::AccessDenied
        && currentRetryCount++ < maxRetryCount);

    if(error.ReadValue() != ErrorCodeValue::Success)
    {
        FAIL_TEST("Failed write file '{0}'", filePath);
    }
    return error;
}
ErrorCode CachedFileTest::ReadFromCache(std::wstring & value)
{
    return cachedFile_->ReadFileContent(value);
}
void CachedFileTest::VerifyContent(std::wstring const & expectedContent, TimeSpan const & waitTimeMax)
{
    TimeSpan waitTime = TimeSpan::Zero;
    TimeSpan retryDelay = TimeSpan::FromMilliseconds(300);

    for(;;)
    {
        std::wstring actualContent = L"";
        ReadFromCache(actualContent);
        if (actualContent == expectedContent)
        {
            break;
        }

        waitTime = waitTime + retryDelay;
        if (waitTime > waitTimeMax)
        {
            FAIL_TEST(
                "Actual Content '{0}' does not match expected Content '{1}'", 
                actualContent, 
                expectedContent);
        }
        else
        {
            Trace.WriteInfo(
                TraceType,
                "Sleep to wait for notifications to be processed");

            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<std::uint32_t>(retryDelay.TotalMilliseconds())));
        }
    }
}

 // Single writer and multiple readers. 
 // Writer continuously writes two strings into a file.
 // Readers continuously read the value from the cache and check the consistency of the data.
 // The data should be either updated or old (i.e. one of the two values that the writer wrote)
//void CachedFileTest::CachedFileTest2()
//{
//    wstring testFilePath = Path::Combine(TestDirectoryName, TestFileName);
//   
//    // Run for 1 minutes
//    int executionTimeInMilliSeconds = 1* 60 * 1000;
//    wstring data[2];
//    data[0] = L"This is a Cached file.";
//    data[1] = L"This is a modified Cached file.";
//    vector<unique_ptr<ManualResetEvent>> readThreadEvents(THREADCOUNT);
//    ManualResetEvent writeThreadEvent(false);
//    atomic_long readErrorCount(0L);
//    long writeErrorCount = 0;
//    // A flag to terminate the threads
//    atomic_bool threadStopFlag(false);
//
//    int i = 0;
//    // Post a write thread
//    Threadpool::Post(
//            [this,&testFilePath, &writeErrorCount,&threadStopFlag,&writeThreadEvent,&i,&data]() -> void
//        {
//            ErrorCode error = ErrorCodeValue::Success;
//            wstring writeContent;
//            
//            while(!threadStopFlag.load())
//            {
//                writeContent = data[(i++ % 2)];
//                error = this->WriteToFile(testFilePath,writeContent);
//                if(!error.IsSuccess())
//                {
//                    FAIL_TEST("Failed ; Write failed");
//                    threadStopFlag.swap(true);
//                    writeErrorCount += 1;
//                    break;
//                }
//                
//                // Sleep for 1 second
//                //Sleep(1 * 1000);
//            }
//
//            writeThreadEvent.Set();
//        });
//   
//    // Post read threads
//    for(int i = 0; i < THREADCOUNT ; ++i)
//    {
//        readThreadEvents[i] = make_unique<ManualResetEvent>();
//        readThreadEvents[i]->Reset();
//        ManualResetEvent *eventPtr = readThreadEvents[i].get();
//        Threadpool::Post(
//            [this,&readErrorCount,eventPtr,&threadStopFlag,&data]() -> void
//        {
//            wstring actualContent;
//            ErrorCode error = ErrorCodeValue::Success;
//            while(!threadStopFlag.load())
//            {
//                error = this->ReadFromCache(actualContent);
//                if(!error.IsSuccess())
//                {
//                    // Readers are allowed to fail after using all retry counts.
//                    LOG_INFO("ReadFromCache failed for thread:{0} with error:{1}",GetCurrentThreadId(),error);
//                }
//                else if(actualContent != data[0] && actualContent != data[1])
//                {
//                    LOG_INFO("actual content:'{0}' did not match either:'{1}' or '{2}'",actualContent,data[0],data[1]);
//                    readErrorCount++;
//                }
//                        
//                //Sleep(1 * 1000);
//            }
//            
//            eventPtr->Set();
//        });
//    }
//
//    Sleep(executionTimeInMilliSeconds);
//
//    // Set the thread termination flag
//    threadStopFlag.swap(true);
//
//    // Wait for the write event
//    writeThreadEvent.WaitOne();
//
//    // Wait for the read events
//    for(int i = 0; i < THREADCOUNT; i++)
//    {
//        readThreadEvents[i]->WaitOne();
//    }
//
//    if(writeErrorCount != 0)
//    {
//        FAIL_TEST("Writer Thread failed");
//    }
//
//    if(readErrorCount.load() != 0)
//    {
//        FAIL_TEST("One or more reader Threads failed");
//    }
//}
