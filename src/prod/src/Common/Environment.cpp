// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Environment.h"
#include <cwchar>
#include <stddef.h>
#include <winbase.h>

#include "Common/DateTime.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/OperationFlags.h"
#include "Common/StringLiteral.h"
#include "Common/Throw.h"
#include "Common/TimeSpan.h"
#include "Common/WinErrorCategory.h"
#include "Common/Path.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.environment;
import opensf.os.identity;
import opensf.os.system;

namespace Common
{
    using namespace std;

    StringLiteral TraceType_Environment = "Environment";

    wstring const Environment::NewLine = L"\r\n";

    void Environment::GetEnvironmentVariable(wstring const & name, wstring& outValue, NOCLEAR)
    {
        auto value = opensf::os::getenv(StringUtility::Utf16ToUtf8(name));
        if (!value) THROW_SYSTEM_ERROR(value.error(), "GetEnvironmentVariable");
        if (value->empty())
            THROW_SYSTEM_ERROR(std::make_error_code(std::errc::no_such_file_or_directory), "GetEnvironmentVariable");
        outValue += StringUtility::Utf8ToUtf16(*value);
    }

    bool Environment::GetEnvironmentVariable(wstring const & name, wstring& outValue, NOTHROW)
    {
        auto value = opensf::os::getenv(StringUtility::Utf16ToUtf8(name));
        outValue = value ? StringUtility::Utf8ToUtf16(*value) : wstring();
        return !outValue.empty();
    }

    void Environment::GetEnvironmentVariable(
        wstring const & name, wstring& outValue, wstring const & defaultValue)
    {
        if (!GetEnvironmentVariable(name, outValue, NOTHROW()))
        {
            outValue.assign( defaultValue );
        }
    }

    void Environment::GetEnvironmentVariable(wstring const & name, wstring& outValue)
    {
        outValue.clear();
        GetEnvironmentVariable(name, outValue, NOCLEAR());
    }

    wstring Environment::GetEnvironmentVariable ( wstring const & name )
    {
        wstring variable;
        GetEnvironmentVariable( name, variable, NOCLEAR() );
        return variable;
    }

    bool Environment::SetEnvironmentVariable(wstring const & name, wstring const& value)
    {
        auto key = StringUtility::Utf16ToUtf8(name);
        return value.empty() ? !opensf::os::unsetenv(key)
                             : !opensf::os::setenv(key, StringUtility::Utf16ToUtf8(value));
    }

    void Environment::GetMachineName( wstring& buffer)
    {
        auto host = opensf::os::hostname();
        if (!host) throw std::system_error(host.error());
        StringUtility::Utf8ToUtf16(*host, buffer);
    }

    void Environment::GetMachineFQDN( wstring& buffer)
    {
        auto name = opensf::os::fully_qualified_hostname();
        if (!name) throw std::system_error(name.error());
        StringUtility::Utf8ToUtf16(*name, buffer);
    }

    void Environment::GetUserName(wstring & buffer)
    {
        if (GetEnvironmentVariable(L"USERNAME", buffer, NOTHROW())) return;
        auto user = opensf::os::current_user();
        if (!user) throw std::system_error(user.error());
        StringUtility::Utf8ToUtf16(user->name, buffer);
    }

    void Environment::GetExecutablePath(wstring & buffer)
    {
        GetExecutableFileName(buffer);
        buffer = Path::GetDirectoryName(buffer);
    }

    wstring Environment::GetExecutablePath()
    {
        wstring path;
        GetExecutablePath(path);
        return path;
    }

    // Returns the name of the dll/exe that linked this Common.lib instance.
    void Environment::GetCurrentModuleFileName(wstring & buffer)
    {
        auto error = GetCurrentModuleFileName2(buffer);
        if (!error.IsSuccess()) THROW(WinError(error.ToHResult()), "GetCurrentModuleFileName");
    }

    void Environment::GetExecutableFileName(wstring & buffer)
    {
        GetModuleFileName(NULL, buffer);
    }

    void Environment::GetModuleFileName(HMODULE module, wstring & buffer)
    {
        auto error = GetModuleFileName2(module, buffer);
        if (!error.IsSuccess()) THROW(WinError(error.ToHResult()), "GetModuleFileName");
    }

    wstring Environment::GetExecutableFileName()
    {
        wstring result;
        GetExecutableFileName(result);
        return result;
    }

    // returns total available memory on the machine in bytes
    // for both Windows and Linux
    Common::ErrorCode Environment::GetAvailableMemoryInBytes(__out DWORDLONG& memoryInMB)
    {
        auto memory = opensf::os::physical_memory();
        if (!memory) return ErrorCode::FromWin32Error(memory.error().value());
        memoryInMB = *memory;
        return ErrorCodeValue::Success;
    }

    // returns the number of processors
    // for both Windows and Linux
    DWORD Environment::GetNumberOfProcessors()
    {
        return opensf::os::processor_count();
    }

    ErrorCode Environment::Expand(wstring const & str, __out wstring & expandedStr)
    {
        if (str.length() == 0) { return ErrorCode(ErrorCodeValue::Success); }

        auto expanded = opensf::os::expand_environment(StringUtility::Utf16ToUtf8(str));
        if (!expanded) return ErrorCode::FromWin32Error(expanded.error().value());
        StringUtility::Utf8ToUtf16(*expanded, expandedStr);
        return ErrorCode(ErrorCodeValue::Success);
    }

    wstring Environment::Expand(wstring const & str)
    {
        wstring expandedStr(L"");
        auto error = Environment::Expand(str, expandedStr);
        if (!error.IsSuccess())
        {
            WriteWarning(
                TraceType_Environment,
                "Environment::Expand failed {0}",
                error);
        }

        return expandedStr;
    }

    bool Environment::ExpandEnvironmentStrings(wstring const & str, __out wstring & expandedStr)
    {
        return Environment::Expand(str, expandedStr).IsSuccess();
    }

    bool Environment::GetEnvironmentMap(__out EnvironmentMap & envMap)
    {
        auto snapshot = opensf::os::environment();
        if (!snapshot) return false;
        for (auto const & [name, value] : *snapshot)
            envMap.emplace(StringUtility::Utf8ToUtf16(name), StringUtility::Utf8ToUtf16(value));
        return true;
    }

    void Environment::FromEnvironmentBlock(
        LPVOID envBlock,
        __out EnvironmentMap & envMap)
    {
        envMap.clear();
        LPWSTR lpszVariable = (LPWSTR) envBlock;

        while (*lpszVariable)
        {
            // ignore the variables that starts with '='
            if (*lpszVariable == L'=')
            {
                lpszVariable += wcslen(lpszVariable) + 1;
                continue;
            }

            wstring variable(lpszVariable);
            size_t pos = variable.find(L'=');
            if (pos != string::npos)
            {
                wstring key = variable.substr(0, pos);
                wstring value = variable.substr(pos + 1);
                envMap.insert(make_pair(key, value));
            }

            lpszVariable += wcslen(lpszVariable) + 1;
        }
    }

    void Environment::ToEnvironmentBlock(
        Common::EnvironmentMap const & envMap,
        __out vector<wchar_t> & envBlock)
    {
        envBlock.resize(0);

        for(auto iter = envMap.begin(); iter != envMap.end(); iter++)
        {
            // push key
            for(auto it = iter->first.begin(); it != iter->first.end(); it++)
            {
                envBlock.push_back(*it);
            }

            // push =
            envBlock.push_back(L'=');

            // push value
            for(auto it = iter->second.begin(); it != iter->second.end(); it++)
            {
                envBlock.push_back(*it);
            }

            // null char
            envBlock.push_back(L'\0');
        }

        envBlock.push_back(L'\0');
    }

    wstring Environment::ToString(EnvironmentMap const & envMap)
    {
        wstring result;
        result.append(L"{");
        for(auto iter = envMap.cbegin(); iter != envMap.cend(); ++iter)
        {
            result.append(L"{");
            result.append(iter->first);
            result.append(L"=");
            result.append(iter->second);
            result.append(L"},");
        }
        result.append(L"}");

        return result;
    }

    ErrorCode Environment::GetCurrentModuleFileName2(__out wstring & moduleFileName)
    {
        auto path = opensf::os::module_path();
        if (!path) return GetModuleFileName2(nullptr, moduleFileName);
        auto bytes = path->u8string();
        StringUtility::Utf8ToUtf16(string(bytes.begin(), bytes.end()), moduleFileName);
        return ErrorCodeValue::Success;
    }

    EnvironmentVariable & EnvironmentVariable::operator = (const std::wstring & newValue)
    {
        Environment::SetEnvironmentVariable(name, newValue);
        currentValue = newValue;

        return *this;
    } // op =

    //
    // Adds the new path value at the end of the current path value
    //
    wstring EnvironmentVariable::AppendDirectoryToPathEnvVarValue(wstring const& currentPathValue, wstring const& pathValueToBeAdded)
    {
        return currentPathValue + static_cast<wchar_t>(opensf::os::path_list_separator()) + pathValueToBeAdded;
    }

    DateTime Environment::GetLastRebootTime()
    {
        auto uptime = opensf::os::uptime();
        if (!uptime) throw std::system_error(uptime.error());
        return DateTime::Now() - TimeSpan::FromMilliseconds(static_cast<double>(uptime->count()));
    }

    string Environment::GetHomeFolder()
    {
        auto user = opensf::os::current_user();
        if (!user) throw std::system_error(user.error());
        return std::move(user->home_directory);
    }

    wstring Environment::GetHomeFolderW()
    {
        return StringUtility::Utf8ToUtf16(GetHomeFolder());
    }

} // end namespace Common
