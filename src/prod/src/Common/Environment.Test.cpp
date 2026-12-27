// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Environment.h"
#include <cstdio>
#include <cstdlib>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "Common/DateTime.h"
#include "Common/File.h"
#include "Common/Path.h"
#include "Common/TraceTaskCodes.h"

#if !defined(PLATFORM_UNIX)
#include "fabriccommon_.h"
#include "fabricruntime_.h"
#include "fabricclient_.h"
#endif

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    #define EnvironmentTraceType "EnvironmentTest"

    using namespace std;

    class EnvironmentTest : protected TextTraceComponent<Common::TraceTaskCodes::Common>
    {
    };

    namespace EnvironmentTestSuite
    {
    struct Cases : EnvironmentTest
    {
        void GetEnviromentMapTest();
        void CopyAssignmentEnvironmentTest();
        void ProcessorCountTest();
        void ToEnvironmentBlockTest();
        void FileVersionTest();
        void LastRebootTimeTest();
    };

    void Cases::GetEnviromentMapTest()
    {
#if defined(PLATFORM_UNIX)
        expect(setenv("_TestEnvVariable1_", "_TestEnvValue1", 1) == 0) << fatal;
#else
        expect(::SetEnvironmentVariableW(L"_TestEnvVariable1_", L"_TestEnvValue1") != 0) << fatal;
#endif

        EnvironmentMap envMap;
        expect(Environment::GetEnvironmentMap(envMap)) << "GetEnvironmentMap" << fatal;
        expect(envMap[L"_TestEnvVariable1_"] == L"_TestEnvValue1") << fatal;
    }
    
    void Cases::CopyAssignmentEnvironmentTest()
    {
        EnvironmentVariable ev(L"TestKey1", L"TestVal1");
        ev = L"TestVal2";
        EnvironmentMap envMap1;
        expect(Environment::GetEnvironmentMap(envMap1)) << "GetEnvironmentMap" << fatal;
        expect(envMap1[L"TestKey1"] == L"TestVal2") << fatal;
        ev = L"TestVal1";
        EnvironmentMap envMap2;
        expect(Environment::GetEnvironmentMap(envMap2)) << "GetEnvironmentMap" << fatal;
        expect(envMap2[L"TestKey1"] == L"TestVal1") << fatal;
    }

#if defined(PLATFORM_UNIX)
    void Cases::ProcessorCountTest()
    {
        std::shared_ptr<FILE> pipe(popen("grep -w \"core id\" /proc/cpuinfo | wc -l", "r"), pclose);
        char buffer[128];
        expect(fgets(buffer, sizeof(buffer), pipe.get()) != nullptr) << fatal;
        std::string_view result(buffer);
        DWORD count = 0;
        expect(std::from_chars(result.data(), result.data() + result.size(), count).ec == std::errc{}) << fatal;
        expect(Environment::GetNumberOfProcessors() == count) << fatal;
    }
#endif
    
#if !defined(PLATFORM_UNIX)
    void Cases::ToEnvironmentBlockTest()
    {
        EnvironmentMap envMap;
        expect(Environment::GetEnvironmentMap(envMap)) << "GetEnvironmentMap" << fatal;

        envMap[L"_TestEnvVariable2_"] = L"_TestEnvValue2";

        vector<wchar_t> envBlock;
        Environment::ToEnvironmentBlock(envMap, envBlock);
        
        expect(::SetEnvironmentStringsW(&(envBlock.front())) != 0) << fatal;

        vector<wchar_t> buffer;
        buffer.resize(36);

        DWORD result = ::GetEnvironmentVariableW(L"_TestEnvVariable2_", &buffer.front(), 36);
        expect(result != (DWORD)0) << fatal;

        wstring testEnvValue2(&buffer.front());

        expect(testEnvValue2 == L"_TestEnvValue2") << fatal;
    }

    void Cases::FileVersionTest()
    {
        ComPointer<IFabricStringResult> commonDllVersion;
        auto hr  = ::FabricGetCommonDllVersion(commonDllVersion.InitializationAddress());
        
        expect(SUCCEEDED(hr) == true) << fatal;
        WriteInfo(EnvironmentTraceType, "CommonDllVersion: {0}", commonDllVersion->get_String());

         
        ComPointer<IFabricStringResult> runtimeDllVersion;
        hr  = ::FabricGetRuntimeDllVersion(runtimeDllVersion.InitializationAddress());
         
        expect(SUCCEEDED(hr) == true) << fatal;
        WriteInfo(EnvironmentTraceType, "RuntimeDllVersion: {0}", runtimeDllVersion->get_String());

        ComPointer<IFabricStringResult> clientDllVersion;
        hr  = ::FabricGetClientDllVersion(clientDllVersion.InitializationAddress());
         
        expect(SUCCEEDED(hr) == true) << fatal;
        WriteInfo(EnvironmentTraceType, "ClientDllVersion: {0}", clientDllVersion->get_String());
     }

     void Cases::LastRebootTimeTest()
     {
         ErrorCode error(ErrorCodeValue::Success);
         DateTime nowTime = DateTime::Now();
         DateTime lastRebootTime = Environment::GetLastRebootTime();
         expect(nowTime > lastRebootTime) << fatal;

         wstring pathToOldFile;
         DateTime oldFileWriteTime;
         Environment::GetEnvironmentVariableW(L"SystemRoot", pathToOldFile);
         Path::CombineInPlace(pathToOldFile, L"System32\\rundll32.exe");
         error = File::GetLastWriteTime(pathToOldFile, oldFileWriteTime);
         expect(error.IsSuccess()) << fatal;
         expect(oldFileWriteTime < lastRebootTime) << fatal;
     }
#endif

    static const boost::ut::suite<"EnvironmentTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "EnvironmentTestSuite/GetEnviromentMapTest"_test = [] { Cases().GetEnviromentMapTest(); };
        "EnvironmentTestSuite/CopyAssignmentEnvironmentTest"_test = [] { Cases().CopyAssignmentEnvironmentTest(); };
#if defined(PLATFORM_UNIX)
        "EnvironmentTestSuite/NativeExpansion"_test = []
        {
            wstring key = L"OPENSF_TEST_EXPANSION";
            wstring value = L"long value with spaces \u4e2d\U0001f680";
            expect(Environment::SetEnvironmentVariable(key, value)) << fatal;
            wstring expanded = L"start/%OPENSF_TEST_EXPANSION%/end";
            expect(Environment::Expand(expanded, expanded).IsSuccess()) << fatal;
            expect(expanded == L"start/" + value + L"/end");
            expect(Environment::SetEnvironmentVariable(key, L"")) << fatal;
            expect(Environment::Expand(L"a%OPENSF_TEST_EXPANSION%b") == L"ab");
            expect(Environment::GetMachineName().find(L'\0') == wstring::npos);
        };
        "EnvironmentTestSuite/ProcessorCountTest"_test = [] { Cases().ProcessorCountTest(); };
#endif
#if !defined(PLATFORM_UNIX)
        "EnvironmentTestSuite/ToEnvironmentBlockTest"_test = [] { Cases().ToEnvironmentBlockTest(); };
        "EnvironmentTestSuite/FileVersionTest"_test = [] { Cases().FileVersionTest(); };
        "EnvironmentTestSuite/LastRebootTimeTest"_test = [] { Cases().LastRebootTimeTest(); };
#endif
    };
    }
}
