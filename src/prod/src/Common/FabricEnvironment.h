// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#endif
#include "Common/ConfigStoreType.h"
#include "Common/GlobalFwd.h"
#include "Common/LinuxPackageManagerType.h"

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
            /* [out] */ ConfigStoreType::Enum & storeType,
            /* [out] */ std::wstring & storeLocation);

        static Common::ErrorCode GetInfrastructureManifest(
            std::wstring const &,
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricRoot(
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricRoot(
            wchar_t const * machineName, /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricBinRoot(
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricBinRoot(
            wchar_t const * machineName, /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricCodePath(
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricCodePath(
            wchar_t const * machineName, /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricCodePath(
            ModuleHandle dllModule, /* [out] */ std::wstring & fabricCodePath);

        static Common::ErrorCode GetFabricCodePath(
            ModuleHandle dllModule, wchar_t const * machineName, /* [out] */ std::wstring & fabricCodePath);

        static Common::ErrorCode GetFabricDataRoot(
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricDataRoot(
            wchar_t const * machineName, /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricLogRoot(
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricLogRoot(
            wchar_t const * machineName, /* [out] */ std::wstring &);

        static Common::ErrorCode GetEnableCircularTraceSession(
            /* [out] */ bool &);

        static Common::ErrorCode GetEnableCircularTraceSession(
            wchar_t const * machineName, /* [out] */ bool &);

        static Common::ErrorCode GetFabricDnsServerIPAddress(
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricDnsServerIPAddress(
            wchar_t const * machineName, /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricIsolatedNetworkInterfaceName(
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricIsolatedNetworkInterfaceName(
            wchar_t const * machineName, /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricHostServicePath(
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricHostServicePath(
            wchar_t const * machineName, /* [out] */ std::wstring &);

        static Common::ErrorCode GetUpdaterServicePath(
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetUpdaterServicePath(
            wchar_t const * machineName, /* [out] */ std::wstring &);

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
            bool, wchar_t const * machineName);

        static Common::ErrorCode SetEnableUnsupportedPreviewFeatures(
            bool, wchar_t const * machineName);

        static Common::ErrorCode GetEnableUnsupportedPreviewFeatures(
            /* [out] */ bool &);

        static Common::ErrorCode SetIsSFVolumeDiskServiceEnabled(
            bool, wchar_t const * machineName);

        static Common::ErrorCode GetIsSFVolumeDiskServiceEnabled(
            /* [out] */ bool &);

        static void GetFabricTracesTestKeyword(
            /* [out] */ std::wstring &);

        static Common::ErrorCode GetRemoveNodeConfigurationValue(/* [out] */ std::wstring &);

        static Common::ErrorCode GetFabricVersion(/* [out] */ std::wstring &);

#if defined(PLATFORM_UNIX)
        static Common::ErrorCode GetLinuxPackageManagerType(/* [out] */ Common::LinuxPackageManagerType::Enum &);

        static Common::ErrorCode SetSfInstalledMoby(
            wchar_t const * fileContents);
#endif

    private:
        static Common::ErrorCode GetRegistryKeyHelper(
            const std::wstring &, const std::wstring &, ErrorCode, wchar_t const *, /* [out] */ std::wstring &);

        static Common::ErrorCode GetRegistryKeyHelper(
            const std::wstring &, const std::wstring &, ErrorCode, wchar_t const *, /* [out] */ std::uint32_t &);

        static Common::ErrorCode GetRegistryKeyHelper(
            RegistryKey &, const std::wstring &, ErrorCode, /* [out] */ std::wstring &);

        static Common::ErrorCode GetRegistryKeyHelper(
            RegistryKey &, const std::wstring &, ErrorCode, /* [out] */ std::uint32_t &);

        static Common::ErrorCode SetRegistryKeyHelper(
            const std::wstring &, const std::wstring &, wchar_t const *);

        static Common::ErrorCode SetRegistryKeyHelper(
            const std::wstring &, std::uint32_t, wchar_t const *);

        static Common::ErrorCode SetRegistryKeyHelper(
            RegistryKey &, const std::wstring &, const std::wstring &);

        static Common::ErrorCode SetRegistryKeyHelper(
            RegistryKey &, const std::wstring &, std::uint32_t);

        static Common::ErrorCode GetEtcConfigValue(
            const std::wstring &, ErrorCode, /* [out] */ std::wstring &);

        static Common::ErrorCode GetEtcConfigValue(
            const std::wstring &, ErrorCode, /* [out] */ std::uint32_t &);

        static Common::ErrorCode SetEtcConfigValue(
            const std::wstring &, const std::wstring &);

        static Common::ErrorCode SetEtcConfigValue(
            const std::wstring &, std::uint32_t);

    private:
#if defined(PLATFORM_UNIX)
        static Common::LinuxPackageManagerType::Enum packageManagerType_;
#endif
    };
}
