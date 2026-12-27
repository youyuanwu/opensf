// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Environment.h"
#include <windows.h>
#include <userenv.h>
#include <winver.h>
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

namespace Common
{
    using namespace std;

    extern StringLiteral TraceType_Environment;

    DWORD_PTR Environment::GetActiveProcessorsMask()
    {
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        return sysInfo.dwActiveProcessorMask;
    }

    ErrorCode Environment::GetEnvironmentMap(HANDLE userTokenHandle, bool inherit, __out EnvironmentMap & envMap)
    {
        LPVOID envBlock;
        if (!::CreateEnvironmentBlock(&envBlock, userTokenHandle, inherit ? TRUE : FALSE))
        {
            return ErrorCode::TraceReturn(
                ErrorCode::FromWin32Error(),
                TraceTaskCodes::Common,
                TraceType_Environment,
                "CreateEnvironmentBlock");
        }

        auto cleanup = [](void * block)
        {
            if (!::DestroyEnvironmentBlock(block))
            {
                TraceWarning(
                    TraceTaskCodes::Common,
                    TraceType_Environment,
                    "DestroyEnvironmentBlock failed. ErrorCode={0}",
                    ErrorCode::FromWin32Error());
            }
        };
        unique_ptr<void, decltype(cleanup)> owner(envBlock, cleanup);
        FromEnvironmentBlock(owner.get(), envMap);
        return ErrorCode(ErrorCodeValue::Success);
    }

    ErrorCode Environment::GetModuleFileName2(HMODULE module, __out wstring & moduleFileName)
    {
        for (DWORD capacity = MAX_PATH; ; capacity *= 2)
        {
            moduleFileName.resize(capacity);
            auto length = ::GetModuleFileNameW(module, moduleFileName.data(), capacity);
            if (!length) return ErrorCode::FromWin32Error();
            if (length < capacity)
            {
                moduleFileName.resize(length);
                return ErrorCodeValue::Success;
            }
        }
    }

    wstring Environment::GetObjectFolder()
    {
        return (filesystem::temp_directory_path() / L".service.fabric").native();
    }

    ErrorCode Environment::GetFileVersion2(__in wstring const & fileName, __out wstring & fileVersion)
    {
        auto dwSize = ::GetFileVersionInfoSize(fileName.c_str(), NULL);
        if (dwSize == 0)
        {
            auto error = ErrorCode::FromWin32Error();
            WriteWarning(
                TraceType_Environment,
                "GetFileVersionInfoSize failed {0}",
                error);
            return error;
        }

        vector<BYTE> buffer;
        buffer.resize(dwSize);

        auto success = ::GetFileVersionInfo(fileName.c_str(), 0, dwSize, (LPVOID)buffer.data());
        if (!success)
        {
            auto error = ErrorCode::FromWin32Error();
            WriteWarning(
                TraceType_Environment,
                "GetFileVersionInfo failed {0}",
                error);
            return error;
        }

        VS_FIXEDFILEINFO * verInfo;
        UINT verInfoLen;
        success = ::VerQueryValue(buffer.data(), TEXT("\\"), (LPVOID*)&verInfo, &verInfoLen);
        if (!success)
        {
            auto error = ErrorCode::FromWin32Error();
            WriteWarning(
                TraceType_Environment,
                "VerQueryValue failed {0}",
                error);
            return error;
        }

        int major = HIWORD(verInfo->dwProductVersionMS);
        int minor = LOWORD(verInfo->dwProductVersionMS);
        int revision = HIWORD(verInfo->dwProductVersionLS);
        int build = LOWORD(verInfo->dwProductVersionLS);

        fileVersion = wformatString("{0}.{1}.{2}.{3}", major, minor, revision, build);
        return ErrorCode(ErrorCodeValue::Success);
    }

    ErrorCode Environment::GetCurrentModuleFileVersion2(__out wstring & fileVersion)
    {
        wstring currentModuleName;
        auto error = Environment::GetCurrentModuleFileName2(currentModuleName);
        if (!error.IsSuccess()) { return error; }

        return Environment::GetFileVersion2(currentModuleName, fileVersion);
    }

} // end namespace Common
