// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Environment.h"
#include <cstdint>
#include <stddef.h>
#include "Common/DateTime.h"
#include "Common/File.h"
#include "Common/Path.h"
#include "Common/TraceTaskCodes.h"

#if !defined(PLATFORM_UNIX)
#include "fabriccommon_.h"
#include "fabricruntime_.h"
#include "fabricclient_.h"
#else
#include "Common/Directory.h"
#include "Common/FabricConstants.h"
#include "Common/FabricEnvironment.h"
#include "Common/Global.h"
#include "Common/Guid.h"
#include "Common/RegistryKey.h"
#endif

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    #define EnvironmentTraceType "EnvironmentTest"


    class EnvironmentTest : protected TextTraceComponent<Common::TraceTaskCodes::Common>
    {
    };

    namespace EnvironmentTestSuite
    {
    struct Cases : EnvironmentTest
    {
        void GetEnviromentMapTest();
        void CopyAssignmentEnvironmentTest();
        void ToEnvironmentBlockTest();
        void FileVersionTest();
        void LastRebootTimeTest();
    };

    void Cases::GetEnviromentMapTest()
    {
        expect(Environment::SetEnvironmentVariable(L"_TestEnvVariable1_", L"_TestEnvValue1")) << fatal;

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

#if !defined(PLATFORM_UNIX)
    void Cases::ToEnvironmentBlockTest()
    {
        EnvironmentMap envMap;
        expect(Environment::GetEnvironmentMap(envMap)) << "GetEnvironmentMap" << fatal;

        envMap[L"_TestEnvVariable2_"] = L"_TestEnvValue2";

        std::vector<wchar_t> envBlock;
        Environment::ToEnvironmentBlock(envMap, envBlock);
        
        expect(::SetEnvironmentStringsW(&(envBlock.front())) != 0) << fatal;

        std::vector<wchar_t> buffer;
        buffer.resize(36);

        DWORD result = ::GetEnvironmentVariableW(L"_TestEnvVariable2_", &buffer.front(), 36);
        expect(result != (DWORD)0) << fatal;

        std::wstring testEnvValue2(&buffer.front());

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

#endif

    void Cases::LastRebootTimeTest()
    {
        auto lastRebootTime = Environment::GetLastRebootTime();
        expect(DateTime::Now() > lastRebootTime) << fatal;
#if !defined(PLATFORM_UNIX)
        std::wstring pathToOldFile;
        DateTime oldFileWriteTime;
        Environment::GetEnvironmentVariableW(L"SystemRoot", pathToOldFile);
        Path::CombineInPlace(pathToOldFile, L"System32\\rundll32.exe");
        auto error = File::GetLastWriteTime(pathToOldFile, oldFileWriteTime);
        expect(error.IsSuccess()) << fatal;
        expect(oldFileWriteTime < lastRebootTime) << fatal;
#endif
    }

    static const boost::ut::suite<"EnvironmentTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "EnvironmentTestSuite/GetEnviromentMapTest"_test = [] { Cases().GetEnviromentMapTest(); };
        "EnvironmentTestSuite/CopyAssignmentEnvironmentTest"_test = [] { Cases().CopyAssignmentEnvironmentTest(); };
        "EnvironmentTestSuite/ProcessorCountTest"_test = []
        {
            expect(Environment::GetNumberOfProcessors() == std::max(1u, std::thread::hardware_concurrency()));
        };
        "EnvironmentTestSuite/LastRebootTimeTest"_test = [] { Cases().LastRebootTimeTest(); };
        "EnvironmentTestSuite/EnvironmentBlockRoundTrip"_test = []
        {
            EnvironmentMap source{{L"EMPTY", L""}, {L"KEY", L"a=b"}, {L"NAME", L"\u4e2d\U0001f680"}};
            std::vector<wchar_t> block;
            Environment::ToEnvironmentBlock(source, block);
            EnvironmentMap result;
            Environment::FromEnvironmentBlock(block.data(), result);
            expect(result == source) << fatal;

            wchar_t special[] = L"=C:=ignored\0invalid\0KEY=first\0key=second\0";
            Environment::FromEnvironmentBlock(special, result);
            expect(result.size() == 1 && result.at(L"KEY") == L"first") << fatal;
        };
        "EnvironmentTestSuite/NativeExpansion"_test = []
        {
            std::wstring key = L"OPENSF_TEST_EXPANSION";
            std::wstring value = L"long value with spaces \u4e2d\U0001f680";
            expect(Environment::SetEnvironmentVariable(key, value)) << fatal;
            std::wstring appended = L"prefix/";
            Environment::GetEnvironmentVariableW(key, appended, NOCLEAR());
            expect(appended == L"prefix/" + value);
            expect(Environment::GetEnvironmentVariable(key) == value);
            std::wstring expanded = L"start/%OPENSF_TEST_EXPANSION%/end";
            expect(Environment::Expand(expanded, expanded).IsSuccess()) << fatal;
            expect(expanded == L"start/" + value + L"/end");
            expect(Environment::SetEnvironmentVariable(key, L"")) << fatal;
            Environment::GetEnvironmentVariable(key, appended, L"fallback");
            expect(appended == L"fallback");
#if defined(PLATFORM_UNIX)
            expect(Environment::Expand(L"a%OPENSF_TEST_EXPANSION%b") == L"ab");
            expect(Environment::Expand(L"a%missing") == L"amissing");
            expect(EnvironmentVariable::AppendDirectoryToPathEnvVarValue(L"/a", L"/b") == L"/a:/b");
#else
            expect(Environment::Expand(L"a%OPENSF_TEST_EXPANSION%b") == L"a%OPENSF_TEST_EXPANSION%b");
            expect(EnvironmentVariable::AppendDirectoryToPathEnvVarValue(L"a", L"b") == L"a;b");
#endif
            expect(Environment::GetMachineName().find(L'\0') == std::wstring::npos);
        };
#if !defined(PLATFORM_UNIX)
        "EnvironmentTestSuite/ToEnvironmentBlockTest"_test = [] { Cases().ToEnvironmentBlockTest(); };
        "EnvironmentTestSuite/FileVersionTest"_test = [] { Cases().FileVersionTest(); };
#else
        "EnvironmentTestSuite/FileBackedNumericSettings"_test = []
        {
            auto const id = Guid::NewGuid().ToString();
            auto const folder = Path::Combine(Directory::GetCurrentDirectory(), id);
            expect(Directory::Create2(folder).IsSuccess()) << fatal;
            struct RestoreSettings
            {
                std::wstring const & folder;
                std::wstring etc = *FabricConstants::FabricEtcConfigPath;
                std::wstring registry = *FabricConstants::FabricRegistryKeyPath;
                std::wstring variable = *FabricEnvironment::EnableCircularTraceSessionEnvironmentVariable;
                ~RestoreSettings()
                {
                    FabricConstants::FabricEtcConfigPath->swap(etc);
                    FabricConstants::FabricRegistryKeyPath->swap(registry);
                    FabricEnvironment::EnableCircularTraceSessionEnvironmentVariable->swap(variable);
                    expect(Directory::Delete(folder, true).IsSuccess());
                }
            } restore{folder};
            *FabricConstants::FabricEtcConfigPath = folder;
            *FabricConstants::FabricRegistryKeyPath = folder;
            *FabricEnvironment::EnableCircularTraceSessionEnvironmentVariable = id;

            RegistryKey key(folder, false);
            expect(key.SetValue(L"Count", 12345u)) << fatal;
            std::uint32_t count = 0;
            expect(key.GetValue(L"Count", count) && count == 12345u);
            expect(key.SetValue(L"Count", UINT32_MAX)) << fatal;
            expect(key.GetValue(L"Count", count) && count == UINT32_MAX);

            expect(key.SetValue(*FabricConstants::EnableCircularTraceSessionRegKeyName, std::wstring(L"0x10\n"))) << fatal;
            bool enabled = false;
            expect(FabricEnvironment::GetEnableCircularTraceSession(enabled).IsSuccess() && enabled);
            expect(FabricEnvironment::SetEnableCircularTraceSession(false, nullptr).IsSuccess());
            expect(FabricEnvironment::GetEnableCircularTraceSession(enabled).IsSuccess() && !enabled);
        };
#endif
    };
    }
}
