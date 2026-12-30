// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#endif
#include "Common/ConfigStoreType.h"
#include "Common/GlobalFwd.h"
#include "Common/LinuxPackageManagerType.h"
#include "Common/Win32Types.h"

namespace Common
{
    class ErrorCode;
    class RegistryKey;

    class FabricEnvironment
    {

    public:
#if defined(PLATFORM_UNIX)
        using ModuleHandle = void *;
#else
        using ModuleHandle = ::HMODULE;
#endif

        static Common::GlobalWString FabricDataRootEnvironmentVariable;
        static Common::GlobalWString FabricRootEnvironmentVariable;
        static Common::GlobalWString FabricBinRootEnvironmentVariable;
        static Common::GlobalWString FabricLogRootEnvironmentVariable;
        static Common::GlobalWString EnableCircularTraceSessionEnvironmentVariable;
        static Common::GlobalWString FabricCodePathEnvironmentVariable;
        static Common::GlobalWString HostedServiceNameEnvironmentVariable;
        static Common::GlobalWString FileConfigStoreEnvironmentVariable;
        static Common::GlobalWString PackageConfigStoreEnvironmentVariable;
        static Common::GlobalWString SettingsConfigStoreEnvironmentVariable;
        static Common::GlobalWString RemoveNodeConfigurationEnvironmentVariable;

        static Common::GlobalWString LogDirectoryRelativeToDataRoot;
        static Common::GlobalWString WindowsFabricRemoveNodeConfigurationRegValue;

        static Common::GlobalWString FabricDnsServerIPAddressEnvironmentVariable;
        static Common::GlobalWString FabricIsolatedNetworkInterfaceNameEnvironmentVariable;

        static Common::GlobalWString FabricHostServicePathEnvironmentVariable;
        static Common::GlobalWString UpdaterServicePathEnvironmentVariable;

        static Common::ErrorCode GetStoreTypeAndLocation(ModuleHandle dllModule,
            ConfigStoreType::Enum & storeType,
            std::wstring & storeLocation);

        static Common::ErrorCode GetInfrastructureManifest(
            std::wstring const &,
            std::wstring &);

        static Common::ErrorCode GetFabricRoot(
            std::wstring &);

        static Common::ErrorCode GetFabricRoot(
            wchar_t const * machineName, std::wstring &);

        static Common::ErrorCode GetFabricBinRoot(
            std::wstring &);

        static Common::ErrorCode GetFabricBinRoot(
            wchar_t const * machineName, std::wstring &);

        static Common::ErrorCode GetFabricCodePath(
            std::wstring &);

        static Common::ErrorCode GetFabricCodePath(
            wchar_t const * machineName, std::wstring &);

        static Common::ErrorCode GetFabricCodePath(
            ModuleHandle dllModule, std::wstring & fabricCodePath);

        static Common::ErrorCode GetFabricCodePath(
            ModuleHandle dllModule, wchar_t const * machineName, std::wstring & fabricCodePath);

        static Common::ErrorCode GetFabricDataRoot(
            std::wstring &);

        static Common::ErrorCode GetFabricDataRoot(
            wchar_t const * machineName, std::wstring &);

        static Common::ErrorCode GetFabricLogRoot(
            std::wstring &);

        static Common::ErrorCode GetFabricLogRoot(
            wchar_t const * machineName, std::wstring &);

        static Common::ErrorCode GetEnableCircularTraceSession(
            unsigned char &);

        static Common::ErrorCode GetEnableCircularTraceSession(
            wchar_t const * machineName, unsigned char &);

        static Common::ErrorCode GetFabricDnsServerIPAddress(
            std::wstring &);

        static Common::ErrorCode GetFabricDnsServerIPAddress(
            wchar_t const * machineName, std::wstring &);

        static Common::ErrorCode GetFabricIsolatedNetworkInterfaceName(
            std::wstring &);

        static Common::ErrorCode GetFabricIsolatedNetworkInterfaceName(
            wchar_t const * machineName, std::wstring &);

        static Common::ErrorCode GetFabricHostServicePath(
            std::wstring &);

        static Common::ErrorCode GetFabricHostServicePath(
            wchar_t const * machineName, std::wstring &);

        static Common::ErrorCode GetUpdaterServicePath(
            std::wstring &);

        static Common::ErrorCode GetUpdaterServicePath(
            wchar_t const * machineName, std::wstring &);

        static Common::ErrorCode SetFabricRoot(
            const std::wstring &);

        static Common::ErrorCode SetFabricRoot(
            const std::wstring &, wchar_t const * machineName);

        static Common::ErrorCode SetFabricBinRoot(
            const std::wstring &);

        static Common::ErrorCode SetFabricBinRoot(
            const std::wstring &, wchar_t const * machineName);

        static Common::ErrorCode SetFabricCodePath(
            const std::wstring &);

        static Common::ErrorCode SetFabricCodePath(
            const std::wstring &, wchar_t const * machineName);

        static Common::ErrorCode SetFabricDataRoot(
            const std::wstring &);

        static Common::ErrorCode SetFabricDataRoot(
            const std::wstring &, wchar_t const * machineName);

        static Common::ErrorCode SetFabricLogRoot(
            const std::wstring &);

        static Common::ErrorCode SetFabricLogRoot(
            const std::wstring &, wchar_t const * machineName);

        static Common::ErrorCode SetEnableCircularTraceSession(
            unsigned char, wchar_t const * machineName);

        static Common::ErrorCode SetEnableUnsupportedPreviewFeatures(
            unsigned char, wchar_t const * machineName);

        static Common::ErrorCode GetEnableUnsupportedPreviewFeatures(
            bool &);

        static Common::ErrorCode SetIsSFVolumeDiskServiceEnabled(
            unsigned char, wchar_t const * machineName);

        static Common::ErrorCode GetIsSFVolumeDiskServiceEnabled(
            bool &);

        static void GetFabricTracesTestKeyword(
            std::wstring &);

        static Common::ErrorCode GetRemoveNodeConfigurationValue(std::wstring &);

        static Common::ErrorCode GetFabricVersion(std::wstring &);

#if defined(PLATFORM_UNIX)
        static Common::ErrorCode GetLinuxPackageManagerType(Common::LinuxPackageManagerType::Enum &);

        static Common::ErrorCode SetSfInstalledMoby(
            wchar_t const * fileContents);
#endif

    private:
        static Common::ErrorCode GetRegistryKeyHelper(
            const std::wstring &, const std::wstring &, ErrorCode, wchar_t const *, std::wstring &);

        static Common::ErrorCode GetRegistryKeyHelper(
            const std::wstring &, const std::wstring &, ErrorCode, wchar_t const *, Win32ULong &);

        static Common::ErrorCode GetRegistryKeyHelper(
            RegistryKey &, const std::wstring &, ErrorCode, std::wstring &);

        static Common::ErrorCode GetRegistryKeyHelper(
            RegistryKey &, const std::wstring &, ErrorCode, Win32ULong &);

        static Common::ErrorCode SetRegistryKeyHelper(
            const std::wstring &, const std::wstring &, wchar_t const *);

        static Common::ErrorCode SetRegistryKeyHelper(
            const std::wstring &, Win32ULong, wchar_t const *);

        static Common::ErrorCode SetRegistryKeyHelper(
            RegistryKey &, const std::wstring &, const std::wstring &);

        static Common::ErrorCode SetRegistryKeyHelper(
            RegistryKey &, const std::wstring &, Win32ULong);

        static Common::ErrorCode GetEtcConfigValue(
            const std::wstring &, ErrorCode, std::wstring &);

        static Common::ErrorCode GetEtcConfigValue(
            const std::wstring &, ErrorCode, Win32ULong &);

        static Common::ErrorCode SetEtcConfigValue(
            const std::wstring &, const std::wstring &);

        static Common::ErrorCode SetEtcConfigValue(
            const std::wstring &, Win32ULong);

    private:
#if defined(PLATFORM_UNIX)
        static Common::LinuxPackageManagerType::Enum packageManagerType_;
#endif
    };
}
