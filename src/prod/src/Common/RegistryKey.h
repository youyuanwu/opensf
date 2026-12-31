// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#endif
#include "Common/macro.h"

namespace Common
{
    class RegistryKey
    {
    public:
        explicit RegistryKey(std::wstring const & name, bool const readOnly = true, bool const openExisting = false);

        RegistryKey(std::wstring const & name, wchar_t const * machineName, bool const readOnly = true, bool const openExisting = false);

        bool GetValue(std::wstring const & name, std::uint32_t & value);

        bool GetValue(std::wstring const & name, std::wstring & value);

        bool GetValue(std::wstring const & name, std::wstring & value, bool expandEnvironmentStrings);

        bool GetValue(std::wstring const & name, std::vector<std::wstring> & value);

        bool SetValue(std::wstring const & name, std::uint32_t value);

        bool SetValue(std::wstring const & name, std::wstring const & value, bool typeRegSZ = false);

        bool SetValue(std::wstring const & name, std::vector<std::wstring> const & value);

        bool SetValue(std::wstring const & name, std::byte const * value, std::uint32_t valueLen);

        bool DeleteValue(std::wstring const & name);

        bool DeleteKey();

        ~RegistryKey();

        __declspec( property(get=GetExisted)) bool Existed;
        bool GetExisted() { return existed_; }

        __declspec( property(get=GetIsValid)) bool IsValid;
        bool GetIsValid() { return error_ == 0; }

        __declspec( property(get=GetError)) std::uint32_t Error;
        std::uint32_t GetError() { return error_; }

    private:
        DENY_COPY(RegistryKey);
        
        std::wstring keyName_;
#if defined(PLATFORM_UNIX)
        void * key_;
#else
        HKEY key_;
#endif
        bool existed_;
        bool initialized_;
        std::uint32_t error_;
    };
}
