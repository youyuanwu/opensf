// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once // intellisense workaround

#include <string>
#include <vector>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#endif
#include "Common/AssertWF.h"
#include "Common/DateTime.h"
#include "Common/EnvironmentMap.h"
#include "Common/ErrorCode.h"
#include "Common/IntegerTypes.h"
#include "Common/OperationFlags.h"
#include "Common/StringLiteral.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"
#include "Common/Win32Types.h"

#if defined(PLATFORM_UNIX)
// Keep the same overloads visible with or without the SDK's Unicode aliases.
#pragma push_macro("GetEnvironmentVariable")
#pragma push_macro("SetEnvironmentVariable")
#pragma push_macro("ExpandEnvironmentStrings")
#undef GetEnvironmentVariable
#undef SetEnvironmentVariable
#undef ExpandEnvironmentStrings
#endif

namespace Common
{
    class Environment :
        Common::TextTraceComponent<Common::TraceTaskCodes::Common>
    {
    public:
#if defined(PLATFORM_UNIX)
        using ModuleHandle = void *;
#else
        using ModuleHandle = HMODULE;
#endif

        static std::wstring const NewLine;

        static void GetEnvironmentVariableW(std::wstring const & name, std::wstring & outValue, NOCLEAR);
        static bool GetEnvironmentVariableW(std::wstring const & name, std::wstring & outValue, NOTHROW);
        static void GetEnvironmentVariableW(std::wstring const & name, std::wstring & outValue);
        static void GetEnvironmentVariableW(std::wstring const & name, std::wstring & outValue, std::wstring const & defaultValue);
        static std::wstring GetEnvironmentVariableW(std::wstring const & name);
        static bool SetEnvironmentVariableW(std::wstring const & name, std::wstring const & value);
        static bool ExpandEnvironmentStringsW(std::wstring const & str, /* [out] */ std::wstring & expandedStr);

#if defined(PLATFORM_UNIX)
        static void GetEnvironmentVariable(std::wstring const & name, std::wstring & value, NOCLEAR flag)
        {
            GetEnvironmentVariableW(name, value, flag);
        }
        static bool GetEnvironmentVariable(std::wstring const & name, std::wstring & value, NOTHROW flag)
        {
            return GetEnvironmentVariableW(name, value, flag);
        }
        static void GetEnvironmentVariable(std::wstring const & name, std::wstring & value)
        {
            GetEnvironmentVariableW(name, value);
        }
        static void GetEnvironmentVariable(std::wstring const & name, std::wstring & value, std::wstring const & defaultValue)
        {
            GetEnvironmentVariableW(name, value, defaultValue);
        }
        static std::wstring GetEnvironmentVariable(std::wstring const & name)
        {
            return GetEnvironmentVariableW(name);
        }
        static bool SetEnvironmentVariable(std::wstring const & name, std::wstring const & value)
        {
            return SetEnvironmentVariableW(name, value);
        }
        static bool ExpandEnvironmentStrings(std::wstring const & str, /* [out] */ std::wstring & expandedStr)
        {
            return ExpandEnvironmentStringsW(str, expandedStr);
        }
#endif

        static std::wstring GetMachineName() { std::wstring result; GetMachineName(result); return result; }
        static void GetMachineName( std::wstring& buffer);
        static void GetMachineFQDN( std::wstring& buffer);

        static void GetUserName(std::wstring & buffer);
        static void GetExecutablePath(std::wstring & buffer);
        static void GetExecutableFileName(std::wstring & buffer);
        static std::wstring GetExecutableFileName();
        static std::wstring GetExecutablePath();
        static void GetCurrentModuleFileName(std::wstring & buffer);
        static std::wstring GetCurrentModuleFileName() {std::wstring result; GetCurrentModuleFileName(result); return result;}
        static void GetModuleFileName(ModuleHandle module, std::wstring & buffer);
        static Win32ULong GetNumberOfProcessors();
        static Common::ErrorCode GetAvailableMemoryInBytes(/* [out] */ uint64 & memoryInBytes);

        static Common::ErrorCode GetCurrentModuleFileName2(/* [out] */ std::wstring & moduleFileName);
        static Common::ErrorCode GetModuleFileName2(ModuleHandle module, /* [out] */ std::wstring & moduleFileName);
        static Common::DateTime GetLastRebootTime();

        static Common::ErrorCode Expand(std::wstring const & str, /* [out] */ std::wstring & expandedStr);
        static std::wstring Expand(std::wstring const & str);
        static bool GetEnvironmentMap(/* [out] */ EnvironmentMap & envMap);

#if !defined(PLATFORM_UNIX)
        static DWORD_PTR GetActiveProcessorsMask();
        static std::wstring GetCurrentModuleFileVersion() { std::wstring result; GetCurrentModuleFileVersion2(result); return result; }
        static Common::ErrorCode GetFileVersion2(__in std::wstring const & fileName, __out std::wstring & fileVersion);
        static Common::ErrorCode GetCurrentModuleFileVersion2(__out std::wstring & fileVersion);
        static Common::ErrorCode GetEnvironmentMap(HANDLE userTokenHandle, bool inherit, __out EnvironmentMap & envMap);
#endif
        static void ToEnvironmentBlock(EnvironmentMap const & envMap, /* [out] */ std::vector<wchar_t> & envBlock);
        static void FromEnvironmentBlock(void * envBlock, /* [out] */ EnvironmentMap & envMap);
        static std::wstring ToString(EnvironmentMap const & envMap);

        static std::string GetHomeFolder();
        static std::wstring GetHomeFolderW();

        static std::wstring GetObjectFolder();
    };

    class EnvironmentVariable
    {
    public:
        EnvironmentVariable(
            const std::wstring &   name,
            const std::wstring &   defaultValue = L"" )
        {
            ASSERT_IF( name.empty(), "environment variable empty");
            
            this->name = name;
            
            Environment::GetEnvironmentVariableW(name, currentValue, NOTHROW());

            if ( currentValue.empty() && !defaultValue.empty() )
            {
                *this = defaultValue;
            }
        } // ctor
        
        std::wstring const& ToString() const
        {
            return currentValue;
        }

        bool Equals( const std::wstring & rhs ) const
        {
            return rhs == currentValue;
        }

        static std::wstring AppendDirectoryToPathEnvVarValue(std::wstring const &currentPathValue, std::wstring const &newDirectory);

        EnvironmentVariable & operator = (const std::wstring & newValue);

        __declspec( property( get=size )) int Count;
        int size()    { return (int)currentValue.size(); }

        __declspec( property( get=empty )) bool IsEmpty;
        bool empty() { return currentValue.empty(); }

    protected:
        std::wstring           name;
        std::wstring           currentValue;
    }; // EnvironmentVariable

};

#if defined(PLATFORM_UNIX)
#pragma pop_macro("ExpandEnvironmentStrings")
#pragma pop_macro("SetEnvironmentVariable")
#pragma pop_macro("GetEnvironmentVariable")
#endif
