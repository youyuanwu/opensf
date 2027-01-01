// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Hosting2/NodeServiceTypes.h"
#include "Hosting2/ProcessActivator.Linux.h"
#include "Hosting2/ActivateProcessRequest.h"
#include "Hosting2/ActivateProcessReply.h"
#include "Hosting2/DeactivateProcessRequest.h"
#include "Hosting2/EndpointCertificateBinding.h"
#include "Hosting2/ConfigureEndpointBindingAndFirewallPolicyRequest.h"
#include "Hosting2/ConfigureEndpointSecurityRequest.h"
#include "Hosting2/StartRegisterApplicationHostReply.h"
#include "Hosting2/HostingConfig.h"
#include "Hosting2/HostedServiceTypes.h"
#include "Hosting2/ProcessActivationManager.h"
#include "Hosting2/ActivatorRequestor.h"
#include "Hosting2/ContainerHelper.h"

#include <poll.h>
#include <sys/eventfd.h>

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.win32.records;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Hosting2;
using namespace ServiceModel;

const StringLiteral TraceType("ProcessActivatorTest");

class ProcessActivatorTest
{
private:
    struct ExitNotification
    {
        ManualResetEvent received;
        std::atomic<int> count{0};
        std::uint32_t code = 0;
        bool success = false;

        void Record(ErrorCode const & error, std::uint32_t exitCode)
        {
            if (++count == 1)
            {
                success = error.IsSuccess();
                code = exitCode;
                received.Set();
            }
        }

        void Verify(std::uint32_t expectedCode)
        {
            expect(received.WaitOne(TimeSpan::FromSeconds(5))) << fatal;
            expect(count.load() == 1) << fatal;
            expect(success) << fatal;
            expect(code == expectedCode) << fatal;
        }
    };

    class SyncEventHandle
    {
    public:
        SyncEventHandle()
        {
            syncEventFD_ = eventfd (0, 0);
            expect(syncEventFD_ != -1) << fatal;
        }

        ~SyncEventHandle()
        {
            int res = close(syncEventFD_);
            expect(res != -1) << fatal;
        }

        void WaitForEvent()
        {
            pollfd ready{syncEventFD_, POLLIN, 0};
            expect(poll(&ready, 1, 10000) == 1) << fatal;
            expect(ready.revents & POLLIN) << fatal;
            std::uint64_t value;
            expect(read(syncEventFD_, &value, sizeof(value)) == sizeof(value)) << fatal;
        }

        int GetEventFD() const
        {
            return syncEventFD_;
        }

    private:
        int syncEventFD_;
    };

    static void ActivateTestProcess(
        Hosting2::ProcessActivator & pa,
        IProcessActivationContextSPtr & processActivationContext,
        bool processBlocksOnCtrlC,
        ProcessWait::WaitCallback const & processExitCallback,
        Common::EnvironmentMap const & emap = Common::EnvironmentMap());
    static void DeactivateTestProcess(Hosting2::ProcessActivator & pa, IProcessActivationContextSPtr processActivationContext);
    static void GetProcessEnvironment(pid_t pid, Common::EnvironmentMap & emapOut);
    static void ProcessEnvironmentTestHelper(Common::EnvironmentMap const & emapIn, Common::EnvironmentMap & emapOut);

public:
    ProcessActivatorTest();

    //void ProcessRedirectionFileRetention();
    //void ProcessRedirectionFileSize();
    //Disabling this test till we resolve 1226706
    //TEST_METHOD(ProcessRedirectionFileSizeLarge);

    static std::wstring GetUnitTestFolder();
    static void DeactivateProcessTest(bool forceTerminateProcess);
    static void ProcessEnvironmentTest();
    static void OpenFileWithRetry(int retryMaxCount, std::wstring const & fileName, File & fileHandle);
    void ProcessRedirectionFileSizeTest(int maxSize);
};

ProcessActivatorTest::ProcessActivatorTest()
{
}

std::wstring ProcessActivatorTest::GetUnitTestFolder()
{
    return Environment::GetExecutablePath();
}

void ProcessActivatorTest::OpenFileWithRetry(int retryMaxCount, std::wstring const & fileName, File & fileHandle)
{
    int retryCount = 0;
    while (++retryCount < retryMaxCount)
    {
        if (auto file = File::open(fileName, {.share = FileShare::Read}))
        {
            fileHandle = std::move(*file);
            break;
        }
    }
    expect(fileHandle.IsValid()) << fatal;
}

void ProcessActivatorTest::ActivateTestProcess(
    Hosting2::ProcessActivator & pa,
    IProcessActivationContextSPtr & processActivationContext,
    bool processBlocksOnCtrlC,
    ProcessWait::WaitCallback const & processExitCallback,
    Common::EnvironmentMap const & emap)
{
    HostingConfig::GetConfig().EnableActivateNoWindow = true;

    std::wstring unitTestsFolder = ProcessActivatorTest::GetUnitTestFolder();
    std::wstring processName = Path::Combine(unitTestsFolder, L"Hosting2.TestProcess.exe");
    std::wstring args = processBlocksOnCtrlC ? L"CtrlCBlock" : L"CtrlCExit";
    std::wstring redirectionFileName = wformatString("{0}_{1}", L"Hosting2TestCtrlC", args);
    std::wstring FabricBinFolder = GetUnitTestFolder();
    std::wstring logFolder = Directory::GetCurrentDirectoryW();

    // Create Event for syncing with the child process.
    // This is needed to ensure that we do not terminate the process before we set the
    // CtrlC handler in the process.
    SyncEventHandle eventHandle;

    // Pass the sync event file descriptor to the
    // child process so that it can signal readiness.
    args += wformatString("\n{0}", eventHandle.GetEventFD());

    // Create process description
    Hosting2::ProcessDescription pd(
            processName,
            args,
            unitTestsFolder,
            emap,
            logFolder,
            logFolder,
            logFolder,
            logFolder,
            false,
            false,
            false,
            false);

    // Create process
    AsyncOperationWaiterSPtr activateWaiter = std::make_shared<AsyncOperationWaiter>();
    auto async = pa.BeginActivate(
            nullptr,
            pd,
            FabricBinFolder,
            processExitCallback,
            TimeSpan::MaxValue,
            [activateWaiter, &pa, &processActivationContext](AsyncOperationSPtr const & operation)
            { activateWaiter->SetError(pa.EndActivate(operation, processActivationContext)); activateWaiter->Set(); },
            pa.Root.CreateAsyncOperationRoot());
    activateWaiter->WaitOne();
    expect(activateWaiter->GetError().IsSuccess()) << fatal;

    // Wait for signal from child process indicating readiness.
    eventHandle.WaitForEvent();
    expect(getpgid(processActivationContext->ProcessId) == processActivationContext->ProcessId) << fatal;
}

void ProcessActivatorTest::DeactivateTestProcess(Hosting2::ProcessActivator & pa, IProcessActivationContextSPtr processActivationContext)
{
    AsyncOperationWaiterSPtr deactivateWaiter = std::make_shared<AsyncOperationWaiter>();
    auto asyncOp = pa.BeginDeactivate(
            processActivationContext,
            TimeSpan::FromSeconds(8),
            [deactivateWaiter, &pa](AsyncOperationSPtr const & operation)
            { deactivateWaiter->SetError(pa.EndDeactivate(operation)); deactivateWaiter->Set(); },
            pa.Root.CreateAsyncOperationRoot());
    deactivateWaiter->WaitOne();
    expect(deactivateWaiter->GetError().IsSuccess()) << fatal;
}

void ProcessActivatorTest::DeactivateProcessTest(bool forceTerminateProcess)
{
    ComponentRootSPtr pRoot = std::make_shared<Common::ComponentRoot>();
    Hosting2::ProcessActivator pa(*pRoot);
    IProcessActivationContextSPtr processActivationContext;

    auto procExited = std::make_shared<ExitNotification>();
    ProcessWait::WaitCallback const processExitCallback =
        [procExited](pid_t, ErrorCode const & error, std::uint32_t exitCode)
        {
            procExited->Record(error, exitCode);
        };

    // Activate the test process.
    ActivateTestProcess(pa, processActivationContext, forceTerminateProcess, processExitCallback);

    auto host = std::make_shared<FabricActivationManager>();
    ProcessActivationManager manager(*host, *host);
    auto const pid = processActivationContext->ProcessId;
    constexpr std::uint64_t instance = 0x100000003ULL;
    auto notified = std::make_shared<std::promise<bool>>();
    auto result = notified->get_future();
    ActivatorRequestor requestor(
        ProcessActivationManagerHolder(manager, host),
        [notified, pid](std::uint32_t processId, std::wstring const & id, ErrorCode const & error, std::uint64_t nodeInstance)
        {
            notified->set_value(error.IsSuccess() && processId == pid && id == L"requestor" && nodeInstance == instance);
        },
        ActivatorRequestorType::ContainerActivatorService, L"requestor", L"", pid, false, instance);
    auto monitorError = requestor.Open();

    // Deactivate the test process.
    DeactivateTestProcess(pa, processActivationContext);

    // Verify process exit callback operation.
    procExited->Verify(forceTerminateProcess ? ProcessActivator::ProcessDeactivateExitCode : 0);
    expect(monitorError.IsSuccess()) << fatal;
    expect(result.wait_for(std::chrono::seconds(5)) == std::future_status::ready) << fatal;
    expect(result.get());
    expect(requestor.Close().IsSuccess());

    HostedService::RunStats stats;
    stats.UpdateProcessActivationStats(true);
    stats.UpdateProcessExitStats(0x80000001u);
    expect(stats.LastExitCode == 0x80000001u);
    expect(stats.GetMaxContinuousFailureCount() == 1u);

    stats.UpdateProcessActivationStats(true);
    stats.UpdateProcessExitStats(procExited->code);
    expect(stats.GetMaxContinuousFailureCount() == 0u);
    expect(stats.ExitFailureCount == 1u);
    expect(stats.ExitCount == 2u);
}

void ProcessActivatorTest::GetProcessEnvironment(pid_t pid, Common::EnvironmentMap & envMap)
{
    // Open /proc/pid/environ for reading.
    std::string envFilePath = "/proc/" + std::to_string(pid) + "/environ";
    std::ifstream envFile(envFilePath.c_str());
    bool fOpen = envFile.is_open();
    expect(fOpen) << fatal;

    // read environment variables.
    char delim = '\0';
    std::string envLine;
    while(std::getline(envFile, envLine, delim))
    {
        // Add environment variable to the map.
        std::wstring envLineW;
        StringUtility::Utf8ToUtf16(envLine, envLineW);
        std::size_t pos = envLineW.find(L'=');
        if (pos != std::string::npos)
        {
            std::wstring key = envLineW.substr(0, pos);
            std::wstring value = envLineW.substr(pos + 1);
            envMap.insert(std::make_pair(key, value));
        }
    }
    envFile.close();
}

void ProcessActivatorTest::ProcessEnvironmentTestHelper(Common::EnvironmentMap const & emapIn, Common::EnvironmentMap & emapOut)
{
    ComponentRootSPtr pRoot = std::make_shared<Common::ComponentRoot>();
    Hosting2::ProcessActivator pa(*pRoot);
    IProcessActivationContextSPtr processActivationContext;

    auto procExited = std::make_shared<ExitNotification>();
    ProcessWait::WaitCallback const processExitCallback =
        [procExited](pid_t, ErrorCode const & error, std::uint32_t exitCode)
        {
            procExited->Record(error, exitCode);
        };

    // Activate the test process.
    ActivateTestProcess(pa, processActivationContext, false, processExitCallback, emapIn);

    // Get the Process' environment.
    GetProcessEnvironment(processActivationContext->ProcessId, emapOut);

    // Deactivate the test process.
    DeactivateTestProcess(pa, processActivationContext);

    // Verify process exit callback operation.
    procExited->Verify(0);
}

void ProcessActivatorTest::ProcessEnvironmentTest()
{
    // Dummy environment variable.
    std::wstring dummyEnvVarKey     = L"DUMMY_ENV_VAR_KEY";
    std::wstring dummyEnvVarValue   = L"DUMMY_ENV_VAR_VALUE_\u4e2d\U0001f680";

    // LD_LIBRARY_PATH specific setup.
    std::wstring ldLibraryPathKey        = L"LD_LIBRARY_PATH";
    std::wstring ldLibraryPathValueGuest = L"/nonexistant/guestenvironment";
    std::wstring ldLibraryPathValueHost  = L"/nonexistant/hostenvironment";

    // Save and clear old value of LD_LIBRARY_PATH before testing
    // in case Hosting2.Test.exe is run with LD_LIBRARY_PATH set.
    std::wstring oldLdLibraryPathValue;
    bool oldLdLibraryPath = Environment::GetEnvironmentVariableW(ldLibraryPathKey, oldLdLibraryPathValue, NOTHROW());
    if (oldLdLibraryPath)
    {
        // Clear the existing value.
        expect(Environment::SetEnvironmentVariableW(ldLibraryPathKey, std::wstring())) << fatal;
    }

    // 1. Test process activation with empty environment.
    Common::EnvironmentMap emapInLD1;
    Common::EnvironmentMap emapOutLD1;
    ProcessEnvironmentTestHelper(emapInLD1, emapOutLD1);
    expect(emapOutLD1.empty()) << fatal;

    // 2. Test process activation with LD_LIBRARY_PATH specified
    // for the guest (i.e. the process we will launch).
    Common::EnvironmentMap emapInLD2;
    Common::EnvironmentMap emapOutLD2;
    emapInLD2[ldLibraryPathKey] = ldLibraryPathValueGuest;
    ProcessEnvironmentTestHelper(emapInLD2, emapOutLD2);
    expect(emapOutLD2.size()==1) << fatal;
    expect(emapOutLD2[ldLibraryPathKey].compare(ldLibraryPathValueGuest) == 0) << fatal;

    // For tests 3 and 4 set LD_LIBRARY_PATH in the host evnironment (i.e. current process).
    expect(Environment::SetEnvironmentVariableW(ldLibraryPathKey, ldLibraryPathValueHost)) << fatal;

    // 3. Test process activation with LD_LIBRARY_PATH specified in the
    // in the host environment and a non empty guest environment.
    Common::EnvironmentMap emapInLD3;
    Common::EnvironmentMap emapOutLD3;
    emapInLD3[dummyEnvVarKey] = dummyEnvVarValue;
    ProcessEnvironmentTestHelper(emapInLD3, emapOutLD3);
    // We should only have two entries.
    expect(emapOutLD3.size()==2) << fatal;
    expect(emapOutLD3[dummyEnvVarKey].compare(dummyEnvVarValue) == 0) << fatal;
    expect(emapOutLD3[ldLibraryPathKey].compare(ldLibraryPathValueHost) == 0) << fatal;

    // 4. Test process activation with LD_LIBRARY_PATH specified for the guest
    // and set in the host environment as well.
    Common::EnvironmentMap emapInLD4;
    Common::EnvironmentMap emapOutLD4;
    emapInLD4[ldLibraryPathKey] = ldLibraryPathValueGuest;
    ProcessEnvironmentTestHelper(emapInLD4, emapOutLD4);
    // We should only have one entry of LD_LIBRARY_PATH.
    expect(emapOutLD4.size()==1) << fatal;
    std::wstring expectedValue = ldLibraryPathValueGuest + L":" + ldLibraryPathValueHost;
    expect(emapOutLD4[ldLibraryPathKey].compare(expectedValue) == 0) << fatal;

    // Unset LD_LIBRARY_PATH in the host evnironment (i.e. current process).
    expect(Environment::SetEnvironmentVariableW(ldLibraryPathKey, std::wstring())) << fatal;

    // Restore old LD_LIBRARY_PATH value if needed.
    if (oldLdLibraryPath)
    {
        expect(Environment::SetEnvironmentVariableW(ldLibraryPathKey, oldLdLibraryPathValue)) << fatal;
    }
}

namespace ProcessActivatorTestSuite
{
struct Cases : ProcessActivatorTest
{
    void ProcessActivationMessagesRoundTrip();
    void RejectContainerImageBeforeDownload();
    void ProcessDeactivationForce();
    void ProcessDeactivationCtrlC();
    void ProcessEnvironment();
};

void Cases::ProcessActivationMessagesRoundTrip()
{
    constexpr std::uint32_t processId = 0x80000003u;
    constexpr std::int64_t timeout = 0x100000009LL;
    ProcessDescription process(
        L"/app/bin", L"--arg", L"/app", EnvironmentMap(), L"log", L"work", L"temp", L"data",
        false, false, false, false);
    ActivateProcessRequest start(processId, L"node", L"app", L"service", process, L"user", timeout, L"/fabric");
    std::vector<std::byte> bytes;
    expect(FabricSerializer::Serialize(&start, bytes).IsSuccess()) << fatal;
    ActivateProcessRequest request;
    expect(FabricSerializer::Deserialize(request, bytes).IsSuccess()) << fatal;
    expect(request.ParentProcessId == processId);
    expect(request.TimeoutInTicks == timeout);
    expect(request.ProcDescription.ExePath == L"/app/bin");
    expect(request.ApplicationServiceId == L"service");
    expect(request.SecurityUserId == L"user");
    expect(!request.IsContainerHost);

    ActivateProcessReply reply(L"service", processId, ErrorCodeValue::OperationFailed, L"failed");
    bytes.clear();
    expect(FabricSerializer::Serialize(&reply, bytes).IsSuccess()) << fatal;
    ActivateProcessReply result;
    expect(FabricSerializer::Deserialize(result, bytes).IsSuccess()) << fatal;
    expect(result.ProcessId == processId);
    expect(result.Error.IsError(ErrorCodeValue::OperationFailed));
    expect(result.ErrorMessage == L"failed");
    // The legacy reply serializes only the process ID, error and message.
    expect(result.get_AppServiceId().empty());

    DeactivateProcessRequest stop(L"parent", request.ApplicationServiceId, timeout);
    bytes.clear();
    expect(FabricSerializer::Serialize(&stop, bytes).IsSuccess()) << fatal;
    DeactivateProcessRequest deactivation;
    expect(FabricSerializer::Deserialize(deactivation, bytes).IsSuccess()) << fatal;
    expect(deactivation.TimeoutInTicks == timeout);
    expect(deactivation.ParentId == L"parent");
    expect(deactivation.ApplicationServiceId == L"service");

    ConfigureEndpointSecurityRequest endpoint(L"sid", 65535, true, L"prefix", L"package", L"node", false);
    bytes.clear();
    expect(FabricSerializer::Serialize(&endpoint, bytes).IsSuccess()) << fatal;
    ConfigureEndpointSecurityRequest decodedEndpoint;
    expect(FabricSerializer::Deserialize(decodedEndpoint, bytes).IsSuccess()) << fatal;
    expect(decodedEndpoint.Port == 65535u);
    expect(decodedEndpoint.IsHttps && !decodedEndpoint.IsSharedPort);

    std::vector<std::int32_t> ports{80, 443, 65535};
    ConfigureEndpointBindingAndFirewallPolicyRequest policy(
        L"node", L"package", {}, false, true, ports, 0x100000001ULL);
    bytes.clear();
    expect(FabricSerializer::Serialize(&policy, bytes).IsSuccess()) << fatal;
    ConfigureEndpointBindingAndFirewallPolicyRequest decodedPolicy;
    expect(FabricSerializer::Deserialize(decodedPolicy, bytes).IsSuccess()) << fatal;
    expect(decodedPolicy.FirewallPorts == ports);
    expect(!decodedPolicy.Cleanup && decodedPolicy.CleanupFirewallPolicy);
    expect(decodedPolicy.NodeInstanceId == 0x100000001ULL);

    auto log = std::make_unique<KtlLogManager::SharedLogContainerSettings>();
    log->LogSize = 0x200000000LL;
    log->Path[0] = L'/';
    auto leaseDuration = TimeSpan::FromTicks(timeout);
    StartRegisterApplicationHostReply registration(
        L"node", 0x100000001ULL, L"name", processId, L"type", L"localhost", L"client", L"/deploy",
        &process, TimeSpan::Zero, leaseDuration, ErrorCodeValue::Success, L"/work",
        {{L"app", L"/data"}}, {}, std::make_shared<KtlLogger::SharedLogSettings>(std::move(log)),
        std::make_shared<KtlLogger::SharedLogSettings>());
    bytes.clear();
    expect(FabricSerializer::Serialize(&registration, bytes).IsSuccess()) << fatal;
    StartRegisterApplicationHostReply registered;
    expect(FabricSerializer::Deserialize(registered, bytes).IsSuccess()) << fatal;
    expect(registered.NodeHostProcessId == processId);
    expect(registered.NodeInstanceId == 0x100000001ULL);
    expect(registered.NodeLeaseHandle == &process);
    expect(registered.NodeLeaseDuration == leaseDuration);
    expect(registered.LogicalApplicationDirectories.at(L"app") == L"/data");
    expect(registered.ApplicationSharedLogSettings != nullptr) << fatal;
    expect(registered.ApplicationSharedLogSettings->Settings.LogSize == 0x200000000LL);
    expect(registered.ApplicationSharedLogSettings->Settings.Path[0] == L'/');
}

#ifdef SF_PROCESS_ONLY_HOSTING
void Cases::RejectContainerImageBeforeDownload()
{
    std::wstring image = L"example/image:1";
    auto error = ContainerHelper::GetContainerHelper().GetContainerImageName(ImageOverridesDescription(), image);
    expect(error.IsError(ErrorCodeValue::NotImplemented));
    expect(image == L"example/image:1");
}
#endif

/* TODO: Removed console-redirection related test cases for now, 
 * as ProcessActivator does not support yet. 
BOOST_AUTO_TEST_CASE(ProcessRedirectionFileRetention)
{    
    int retentionCount = 5;
    LONG maxSize = 20480;
    HostingConfig::GetConfig().EnableActivateNoWindow = true;

    wstring unitTestsFolder = ProcessActivatorTest::GetUnitTestFolder();
    wstring processName = Path::Combine(unitTestsFolder, L"Hosting2.TestProcess.exe");
    wstring redirectionFileName = L"Hosting2TestProcessLog";

    auto pRoot = make_shared<Common::ComponentRoot>();
    wstring FabricBinFolder = GetUnitTestFolder();

    Hosting2::ProcessActivator pa(*pRoot);

    // Process Description
    wstring logFolder = Directory::GetCurrentDirectoryW();
    
    Common::EnvironmentMap emap;
    Hosting2::ProcessDescription pd(
        processName,
        L"consoleWrite", 
        unitTestsFolder, 
        emap, 
        logFolder,
        logFolder, 
        logFolder,
        logFolder, 
        true,
        true,
        false,
        false,
        redirectionFileName, 
        retentionCount,
        maxSize);
    
    // Activate multiple processes
    std::atomic<int> procNum = 1;
    for (int i = 0 ; i < 5; i++)
    {
        AsyncOperationWaiterSPtr activateWaiter = make_shared<AsyncOperationWaiter>();
        IProcessActivationContextSPtr processActivationContext;
        auto async = pa.BeginActivate(
            nullptr,
            pd, 
            FabricBinFolder,
            [&procNum](Common::Handle const & , Common::ErrorCode const & ) { --procNum; printf("Child Process exited.\n"); },
            TimeSpan::MaxValue,
            [activateWaiter, &pa, &processActivationContext](AsyncOperationSPtr const & operation)
            { activateWaiter->SetError(pa.EndActivate(operation, processActivationContext)); activateWaiter->Set(); },
            pRoot->CreateAsyncOperationRoot());
        
        activateWaiter->WaitOne();
        VERIFY_IS_TRUE(activateWaiter->GetError().IsSuccess());
        while(procNum != 0)
        {
            usleep(100000);
        }
        ++procNum;
        processActivationContext->TerminateAndCleanup(false, 0);
    }

    // Look for files
    wstring outPattern = redirectionFileName;
    outPattern.append(L"*.out*");
    wstring errPattern = redirectionFileName;
    errPattern.append(L"*.err*");

    vector<wstring> outFiles = Common::Directory::Find(logFolder, outPattern, retentionCount, false);
    Trace.WriteInfo(TraceType, "Found {0} files. Expected {1}", outFiles.size(), retentionCount);

    for(wstring outfile : outFiles)
        Common::File::Delete(outfile, false);

    vector<wstring> errFiles = Common::Directory::Find(logFolder, errPattern, retentionCount, false);
    Trace.WriteInfo(TraceType, "Found {0} files. Expected {1}", errFiles.size(), retentionCount);

    for(wstring errfile : errFiles)
        Common::File::Delete(errfile, false);

    // Verify that the files generated are not more than the retention count.
    VERIFY_IS_TRUE((outFiles.size() == static_cast<size_t>(retentionCount)), L"Found different number files than expected");
}

BOOST_AUTO_TEST_CASE(ProcessRedirectionFileSize)
{
    ProcessRedirectionFileSizeTest(5);
}*/

void Cases::ProcessDeactivationForce()
{
    DeactivateProcessTest(true);
}

void Cases::ProcessDeactivationCtrlC()
{
    DeactivateProcessTest(false);
}

void Cases::ProcessEnvironment()
{
    ProcessEnvironmentTest();
}

static const boost::ut::suite<"ProcessActivatorTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    "ProcessActivatorTestSuite/ProcessActivationMessagesRoundTrip"_test = [] { Cases().ProcessActivationMessagesRoundTrip(); };
#ifdef SF_PROCESS_ONLY_HOSTING
    "ProcessActivatorTestSuite/RejectContainerImageBeforeDownload"_test = [] { Cases().RejectContainerImageBeforeDownload(); };
#endif
    "ProcessActivatorTestSuite/ProcessDeactivationForce"_test = [] { Cases().ProcessDeactivationForce(); };
    "ProcessActivatorTestSuite/ProcessDeactivationCtrlC"_test = [] { Cases().ProcessDeactivationCtrlC(); };
    "ProcessActivatorTestSuite/ProcessEnvironment"_test = [] { Cases().ProcessEnvironment(); };
};
}


//Disabling this test till we resolve 1226706
//void ProcessActivatorTest::ProcessRedirectionFileSizeLarge()
//{
//    ProcessRedirectionFileSizeTest(1024);
//}

