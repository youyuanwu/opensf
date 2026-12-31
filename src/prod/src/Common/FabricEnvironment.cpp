// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricEnvironment.h"
#include <cstdlib>
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/ConfigStoreType.h"
#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/FabricConstants.h"
#include "Common/File.h"
#include "Common/FileWriter.h"
#include "Common/Global.h"
#include "Common/LinuxPackageManagerType.h"
#include "Common/OperationFlags.h"
#include "Common/Path.h"
#include "Common/RegistryKey.h"

import std;
import opensf.common.formatting;
import opensf.common.strings;

using namespace Common;

// Environment variables
GlobalWString FabricEnvironment::FabricDataRootEnvironmentVariable = make_global<std::wstring>(L"FabricDataRoot");
GlobalWString FabricEnvironment::FabricRootEnvironmentVariable = make_global<std::wstring>(L"FabricRoot");
GlobalWString FabricEnvironment::FabricBinRootEnvironmentVariable = make_global<std::wstring>(L"FabricBinRoot");
GlobalWString FabricEnvironment::FabricLogRootEnvironmentVariable = make_global<std::wstring>(L"FabricLogRoot");
GlobalWString FabricEnvironment::EnableCircularTraceSessionEnvironmentVariable = make_global<std::wstring>(L"EnableCircularTraceSession");
GlobalWString FabricEnvironment::FabricCodePathEnvironmentVariable = make_global<std::wstring>(L"FabricCodePath");
GlobalWString FabricEnvironment::HostedServiceNameEnvironmentVariable = make_global<std::wstring>(L"HostedServiceName");
GlobalWString FabricEnvironment::FileConfigStoreEnvironmentVariable = make_global<std::wstring>(L"FabricConfigFileName");
GlobalWString FabricEnvironment::PackageConfigStoreEnvironmentVariable = make_global<std::wstring>(L"FabricPackageFileName");
GlobalWString FabricEnvironment::SettingsConfigStoreEnvironmentVariable = make_global<std::wstring>(L"FabricSettingsFileName");
GlobalWString FabricEnvironment::RemoveNodeConfigurationEnvironmentVariable = make_global<std::wstring>(L"RemoveNodeConfiguration");
GlobalWString FabricEnvironment::WindowsFabricRemoveNodeConfigurationRegValue = make_global<std::wstring>(L"RemoveNodeConfiguration");
GlobalWString FabricEnvironment::FabricDnsServerIPAddressEnvironmentVariable = make_global<std::wstring>(L"FabricDnsServerIPAddress");
GlobalWString FabricEnvironment::FabricIsolatedNetworkInterfaceNameEnvironmentVariable = make_global<std::wstring>(L"FabricIsolatedNetworkInterfaceName");
GlobalWString FabricEnvironment::FabricHostServicePathEnvironmentVariable = make_global<std::wstring>(L"FabricHostServicePath");
GlobalWString FabricEnvironment::UpdaterServicePathEnvironmentVariable = make_global<std::wstring>(L"UpdaterServicePath");

#if defined(PLATFORM_UNIX)
LinuxPackageManagerType::Enum FabricEnvironment::packageManagerType_ = LinuxPackageManagerType::Enum::Unknown;
#endif

// Determining what configuration store to use uses the following logic

// If FabricConfigFileName environment variable is set, then use Cfg store 
// If FabricPackageFileName environment variable is set, the use Package store
// If either of the above variables are not set, then
//     first try to locate CFG file from the executable path and module path, if found use Cfg store
//     second try to locate Package file from the module path, if found use Package store

ErrorCode FabricEnvironment::GetStoreTypeAndLocation(
    ModuleHandle dllModule,
    /* [out] */ ConfigStoreType::Enum & storeType,
    /* [out] */ std::wstring & storeLocation)
{
    storeType = ConfigStoreType::Unknown;
    storeLocation.resize(0);

    if (Environment::GetEnvironmentVariableW(FabricEnvironment::FileConfigStoreEnvironmentVariable, /* out */ storeLocation, Common::NOTHROW()))
    {
        storeType = ConfigStoreType::Cfg;
        Path::MakeAbsolute(storeLocation);
        return (File::Exists(storeLocation) ? ErrorCode(ErrorCodeValue::Success) : ErrorCode(ErrorCodeValue::NotFound));
    }

    if (Environment::GetEnvironmentVariableW(FabricEnvironment::PackageConfigStoreEnvironmentVariable, /* out */ storeLocation, Common::NOTHROW()))
    {
        storeType = ConfigStoreType::Package;
        Path::MakeAbsolute(storeLocation);
        return (File::Exists(storeLocation) ? ErrorCode(ErrorCodeValue::Success) : ErrorCode(ErrorCodeValue::NotFound));
    }

    if (Environment::GetEnvironmentVariableW(FabricEnvironment::SettingsConfigStoreEnvironmentVariable, /* out */ storeLocation, Common::NOTHROW()))
    {
        storeType = ConfigStoreType::SettingsFile;
        Path::MakeAbsolute(storeLocation);
        return (File::Exists(storeLocation) ? ErrorCode(ErrorCodeValue::Success) : ErrorCode(ErrorCodeValue::NotFound));
    }

    std::wstring executableFileName;
    std::wstring executablePath;

    // option 1: PACKAGE: check if Fabric.Package.Current.xml is present in [exepath]\\..
    Environment::GetExecutablePath(executablePath);

    storeLocation.resize(0);
    storeLocation = executablePath;
    Path::CombineInPlace(storeLocation, L"..");
    Path::CombineInPlace(storeLocation, FabricConstants::DefaultPackageConfigStoreLocation);
    if (File::Exists(storeLocation))
    {
        storeType = ConfigStoreType::Package;
        return ErrorCode(ErrorCodeValue::Success);
    }

    // option 2: PACKAGE: check if Fabric.Package.Current.xml is present in [dllModulePath]\\..
    std::wstring dllModulePath;
    std::wstring moduleFileName;
    auto moduleError = Environment::GetModuleFileName2(dllModule, moduleFileName);
    if (!moduleError.IsSuccess()) return moduleError;
    dllModulePath = Path::GetDirectoryName(moduleFileName);

    storeLocation.resize(0);
    storeLocation = dllModulePath;
    Path::CombineInPlace(storeLocation, L"..");
    Path::CombineInPlace(storeLocation, FabricConstants::DefaultPackageConfigStoreLocation);
    if (File::Exists(storeLocation))
    {
        storeType = ConfigStoreType::Package;
        return ErrorCode(ErrorCodeValue::Success);
    }

    // option 3: CFG: check if exe.cfg is present
    Environment::GetExecutableFileName(executableFileName);

    storeLocation.resize(0);
    storeLocation = executableFileName;
    storeLocation.append(L".cfg");
    if (File::Exists(storeLocation))
    {
        storeType = ConfigStoreType::Cfg;
        return ErrorCode(ErrorCodeValue::Success);
    }

    // option 4: CFG: check if FabricConfig.cfg is present next to the executable
    storeLocation.resize(0);
    storeLocation = executablePath;
    Path::CombineInPlace(storeLocation, FabricConstants::DefaultFileConfigStoreLocation);
    if (File::Exists(storeLocation))
    {
        storeType = ConfigStoreType::Cfg;
        return ErrorCode(ErrorCodeValue::Success);
    }

    // option 5: CFG: check if FabricConfig.cfg is present next to Fabric DLLs
    storeLocation.resize(0);
    storeLocation = dllModulePath;
    Path::CombineInPlace(storeLocation, FabricConstants::DefaultFileConfigStoreLocation);
    if (File::Exists(storeLocation))
    {
        storeType = ConfigStoreType::Cfg;
        return ErrorCode(ErrorCodeValue::Success);
    }

    // option 6: Settings: check if FabricHostSettings.xml is present in the dataroot
    std::wstring fabricDataRoot;
    auto error = GetFabricDataRoot(fabricDataRoot);
    if (!error.IsSuccess() && !error.IsError(ErrorCodeValue::FabricDataRootNotFound))
    {
        return error;
    }

    if (error.IsSuccess())
    {
        storeLocation.resize(0);
        storeLocation = fabricDataRoot;
        Path::CombineInPlace(storeLocation, FabricConstants::DefaultSettingsConfigStoreLocation);
        if (File::Exists(storeLocation))
        {
            storeType = ConfigStoreType::SettingsFile;
            return ErrorCode(ErrorCodeValue::Success);
        }
    }

    // option 7: Settings: check if FabricHostSettings.xml is present in the exePath
    storeLocation.resize(0);
    storeLocation = executablePath;
    Path::CombineInPlace(storeLocation, FabricConstants::DefaultSettingsConfigStoreLocation);
    if (File::Exists(storeLocation))
    {
        storeType = ConfigStoreType::SettingsFile;
        return ErrorCode(ErrorCodeValue::Success);
    }

    // option 8: Settings: check if FabricClientSettings.xml is present in the current folder
    storeLocation.resize(0);
    storeLocation = Directory::GetCurrentDirectoryW();
    Path::CombineInPlace(storeLocation, FabricConstants::DefaultClientSettingsConfigStoreLocation);
    if (File::Exists(storeLocation))
    {
        storeType = ConfigStoreType::SettingsFile;
        return ErrorCode(ErrorCodeValue::Success);
    }

    // option 9: Settings: check if FabricClientSettings.xml is present next to Fabric DLLs
    storeLocation.resize(0);
    storeLocation = dllModulePath;
    Path::CombineInPlace(storeLocation, FabricConstants::DefaultClientSettingsConfigStoreLocation);
    if (File::Exists(storeLocation))
    {
        storeType = ConfigStoreType::SettingsFile;
        return ErrorCode(ErrorCodeValue::Success);
    }

    // all options to locate configuration store information failed, use None (empty) store
    storeType = ConfigStoreType::None;
    storeLocation.resize(0);
    storeLocation = L"";

    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode FabricEnvironment::GetFabricVersion(/* [out] */ std::wstring & fabricVersion)
{
#if defined(PLATFORM_UNIX)
    std::wstring versionFile = Path::Combine(Environment::GetExecutablePath(), L"ClusterVersion");
    File fileReader;
    auto error = fileReader.TryOpen(versionFile, Common::FileMode::Open, Common::FileAccess::Read, Common::FileShare::Read);
    if (!error.IsSuccess())
    {
        return error;
    }

    std::int64_t fileSize = fileReader.size();
    std::size_t size = static_cast<std::size_t>(fileSize);

    std::string text;
    text.resize(size);
    fileReader.Read(&text[0], static_cast<int>(size));
    fileReader.Close();

    StringWriter(fabricVersion).Write(text);
#else
    fabricVersion = FileVersion::GetCurrentExeVersion();
#endif
    return ErrorCode(ErrorCodeValue::Success);
}

#if defined(PLATFORM_UNIX)
ErrorCode FabricEnvironment::GetLinuxPackageManagerType(/* [out] */ LinuxPackageManagerType::Enum & packageManagerType)
{
    if (packageManagerType_ == LinuxPackageManagerType::Enum::Unknown)
    {
        if (system("/usr/bin/dpkg --search /usr/bin/dpkg >/dev/null 2>&1") == 0)
        {
            packageManagerType_ = LinuxPackageManagerType::Enum::Deb;
        }
        else if (system("/usr/bin/rpm -q -f /usr/bin/rpm >/dev/null 2>&1") == 0)
        {
            packageManagerType_ = LinuxPackageManagerType::Enum::Rpm;
        }
        else
        {
            packageManagerType_ = LinuxPackageManagerType::Enum::Unknown;
        }
    }

    packageManagerType = packageManagerType_;
       
    return ErrorCode(ErrorCodeValue::Success);
}
#endif

ErrorCode FabricEnvironment::GetFabricRoot(/* [out] */ std::wstring & fabricRoot)
{
    return GetFabricRoot(nullptr, fabricRoot);
}

ErrorCode FabricEnvironment::GetFabricRoot(wchar_t const * machineName, /* [out] */ std::wstring & fabricRoot)
{
    return GetRegistryKeyHelper(FabricConstants::FabricRootRegKeyName, FabricRootEnvironmentVariable, ErrorCodeValue::FabricDataRootNotFound, machineName, fabricRoot);
}

ErrorCode FabricEnvironment::GetFabricBinRoot(/* [out] */ std::wstring & fabricBinRoot)
{
    return GetFabricBinRoot(nullptr, fabricBinRoot);

}

ErrorCode FabricEnvironment::GetFabricBinRoot(wchar_t const * machineName, /* [out] */ std::wstring & fabricBinRoot)
{
    return GetRegistryKeyHelper(FabricConstants::FabricBinRootRegKeyName, FabricBinRootEnvironmentVariable, ErrorCodeValue::FabricBinRootNotFound, machineName, fabricBinRoot);
}

ErrorCode FabricEnvironment::GetFabricCodePath(/* [out] */ std::wstring & fabricCodePath)
{
    return GetFabricCodePath(nullptr, nullptr, fabricCodePath);
}

ErrorCode FabricEnvironment::GetFabricCodePath(wchar_t const * machineName, /* [out] */ std::wstring & fabricCodePath)
{
    return GetFabricCodePath(nullptr, machineName, fabricCodePath);
}

ErrorCode FabricEnvironment::GetFabricCodePath(ModuleHandle dllModule, /* [out] */ std::wstring & fabricCodePath)
{
    return GetFabricCodePath(dllModule, nullptr, fabricCodePath);
}

ErrorCode FabricEnvironment::GetFabricCodePath(ModuleHandle dllModule, wchar_t const * machineName, /* [out] */ std::wstring & fabricCodePath)
{
    if (machineName == nullptr || machineName[0] == 0)
    {
        ErrorCode result = ErrorCode(ErrorCodeValue::FabricCodePathNotFound);
        bool fabricCodePathEnvFound = Environment::GetEnvironmentVariable(FabricCodePathEnvironmentVariable, fabricCodePath, Common::NOTHROW());
        if (fabricCodePathEnvFound)
        {
            return Environment::Expand(fabricCodePath, fabricCodePath);
        }

#if defined(PLATFORM_UNIX)
        return GetEtcConfigValue(FabricConstants::FabricCodePathRegKeyName, ErrorCodeValue::FabricCodePathNotFound, fabricCodePath);
#else
        RegistryKey regKey(FabricConstants::FabricRegistryKeyPath, true, true);
        if (regKey.IsValid)
        {
            result = GetRegistryKeyHelper(regKey, FabricConstants::FabricCodePathRegKeyName, ErrorCodeValue::FabricCodePathNotFound, fabricCodePath);
            if (!result.IsError(ErrorCodeValue::FabricCodePathNotFound))
            {
                return result;
            }
        }
#endif

        if (dllModule)
        {
            // incase of xcopy deployment return the path of the DLL (FabricCommon)
            std::wstring moduleFileName;
            auto moduleError = Environment::GetModuleFileName2(dllModule, moduleFileName);
            if (!moduleError.IsSuccess()) return moduleError;

            fabricCodePath = Path::GetDirectoryName(moduleFileName);
            result = ErrorCode(ErrorCodeValue::Success);
        }

        return result;
    }
    else
    {
#if defined(PLATFORM_UNIX)
        Assert::CodingError("Getting registry configuration from remote not supported in linux");
#else
        RegistryKey regKey(FabricConstants::FabricRegistryKeyPath, machineName, true, true);
        return GetRegistryKeyHelper(regKey, FabricConstants::FabricCodePathRegKeyName, ErrorCodeValue::FabricCodePathNotFound, fabricCodePath);
#endif  
    }
}

ErrorCode FabricEnvironment::GetFabricDataRoot(/* [out] */ std::wstring & fabricDataRoot)
{
    return GetFabricDataRoot(nullptr, fabricDataRoot);
}

ErrorCode FabricEnvironment::GetFabricDataRoot(wchar_t const * machineName, /* [out] */ std::wstring & fabricDataRoot)
{
    return GetRegistryKeyHelper(FabricConstants::FabricDataRootRegKeyName, FabricDataRootEnvironmentVariable, ErrorCodeValue::FabricDataRootNotFound, machineName, fabricDataRoot);
}

ErrorCode FabricEnvironment::GetFabricLogRoot(/* [out] */ std::wstring & fabricLogRoot)
{
    return GetFabricLogRoot(nullptr, fabricLogRoot);
}

ErrorCode FabricEnvironment::GetFabricLogRoot(wchar_t const * machineName, /* [out] */ std::wstring & fabricLogRoot)
{
    return GetRegistryKeyHelper(FabricConstants::FabricLogRootRegKeyName, FabricLogRootEnvironmentVariable, ErrorCodeValue::FabricLogRootNotFound, machineName, fabricLogRoot);
}

ErrorCode FabricEnvironment::GetEnableCircularTraceSession(/* [out] */ bool & enableCircularTraceSession)
{
    return GetEnableCircularTraceSession(nullptr, enableCircularTraceSession);
}

ErrorCode FabricEnvironment::GetEnableCircularTraceSession(wchar_t const * machineName, /* [out] */ bool & enableCircularTraceSession)
{
    // Default to false and ignore if not present
    std::uint32_t val = 0;
    auto err = GetRegistryKeyHelper(FabricConstants::EnableCircularTraceSessionRegKeyName, EnableCircularTraceSessionEnvironmentVariable, ErrorCodeValue::Success, machineName, val);
    enableCircularTraceSession = val != 0;
    return err;
}

ErrorCode FabricEnvironment::GetRemoveNodeConfigurationValue(/* [out] */ std::wstring & removeNodeConfigurationValue)
{
    return GetRegistryKeyHelper(WindowsFabricRemoveNodeConfigurationRegValue, RemoveNodeConfigurationEnvironmentVariable, ErrorCodeValue::FabricRemoveConfigurationValueNotFound, nullptr, removeNodeConfigurationValue);
}

ErrorCode FabricEnvironment::GetFabricDnsServerIPAddress(/* [out] */ std::wstring & dnsServerIPAddress)
{
    return GetFabricDnsServerIPAddress(nullptr, dnsServerIPAddress);
}

ErrorCode FabricEnvironment::GetFabricDnsServerIPAddress(wchar_t const * machineName, /* [out] */ std::wstring & dnsServerIPAddress)
{
    return GetRegistryKeyHelper(FabricConstants::FabricDnsServerIPAddressRegKeyName, FabricDnsServerIPAddressEnvironmentVariable, ErrorCodeValue::DnsServerIPAddressNotFound, machineName, dnsServerIPAddress);
}

ErrorCode FabricEnvironment::GetFabricIsolatedNetworkInterfaceName(/* [out] */ std::wstring & isolatedNetworkInterfaceName)
{
    return GetFabricIsolatedNetworkInterfaceName(nullptr, isolatedNetworkInterfaceName);
}

ErrorCode FabricEnvironment::GetFabricIsolatedNetworkInterfaceName(wchar_t const * machineName, /* [out] */ std::wstring & isolatedNetworkInterfaceName)
{
    return GetRegistryKeyHelper(FabricConstants::FabricIsolatedNetworkInterfaceRegKeyName, FabricIsolatedNetworkInterfaceNameEnvironmentVariable, 
        ErrorCodeValue::IsolatedNetworkInterfaceNameNotFound, machineName, isolatedNetworkInterfaceName);
}

ErrorCode FabricEnvironment::GetFabricHostServicePath(/* [out] */ std::wstring & fabricHostServicePath)
{
    return GetFabricHostServicePath(nullptr, fabricHostServicePath);
}

ErrorCode FabricEnvironment::GetFabricHostServicePath(wchar_t const * machineName, /* [out] */ std::wstring & fabricHostServicePath)
{
    return GetRegistryKeyHelper(FabricConstants::FabricHostServicePathRegKeyName, FabricHostServicePathEnvironmentVariable, ErrorCodeValue::FabricHostServicePathNotFound, machineName, fabricHostServicePath);
}

ErrorCode FabricEnvironment::GetUpdaterServicePath(/* [out] */ std::wstring & updaterServicePath)
{
    return GetUpdaterServicePath(nullptr, updaterServicePath);
}

ErrorCode FabricEnvironment::GetUpdaterServicePath(wchar_t const * machineName, /* [out] */ std::wstring & updaterServicePath)
{
    return GetRegistryKeyHelper(FabricConstants::UpdaterServicePathRegKeyName, UpdaterServicePathEnvironmentVariable, ErrorCodeValue::UpdaterServicePathNotFound, machineName, updaterServicePath);
}

ErrorCode FabricEnvironment::GetRegistryKeyHelper(const std::wstring & name, const std::wstring & environmentVariable, ErrorCode valueNotFound, wchar_t const * machineName, /* [out] */ std::wstring & value)
{
    if (machineName == nullptr || machineName[0] == 0)
    {

        bool envVarFound = Environment::GetEnvironmentVariable(environmentVariable, value, Common::NOTHROW());
        if (envVarFound)
        {
            return Environment::Expand(value, value);
        }

#if defined(PLATFORM_UNIX)
        return GetEtcConfigValue(name, valueNotFound, value);
#else
        RegistryKey regKey(FabricConstants::FabricRegistryKeyPath, true, true);
        return GetRegistryKeyHelper(regKey, name, valueNotFound, value);
#endif
    }
    else
    {
#if defined(PLATFORM_UNIX)
        Assert::CodingError("Getting registry configuration from remote not supported in linux");
#else
        RegistryKey regKey(FabricConstants::FabricRegistryKeyPath, machineName, true, true);
        return GetRegistryKeyHelper(regKey, name, valueNotFound, value);
#endif      
    }
}

ErrorCode FabricEnvironment::GetRegistryKeyHelper(const std::wstring & name, const std::wstring & environmentVariable, ErrorCode valueNotFound, wchar_t const * machineName, /* [out] */ std::uint32_t & value)
{
    if (machineName == nullptr || machineName[0] == 0)
    {

        std::wstring envValue;
        bool envVarFound = Environment::GetEnvironmentVariable(environmentVariable, envValue, Common::NOTHROW());
        if (envVarFound)
        {
            value = envValue.compare(L"0") != 0;
            return ErrorCode::Success();
        }

#if defined(PLATFORM_UNIX)
        return GetEtcConfigValue(name, valueNotFound, value);
#else
        RegistryKey regKey(FabricConstants::FabricRegistryKeyPath, true, true);
        return GetRegistryKeyHelper(regKey, name, valueNotFound, value);
#endif
    }
    else
    {
#if defined(PLATFORM_UNIX)
        Assert::CodingError("Getting registry configuration from remote not supported in linux");
#else
        RegistryKey regKey(FabricConstants::FabricRegistryKeyPath, machineName, true, true);
        return GetRegistryKeyHelper(regKey, name, valueNotFound, value);
#endif      
    }
}

ErrorCode FabricEnvironment::SetEtcConfigValue(const std::wstring & name, const std::wstring & value)
{
    std::wstring pathToConfigSetting = Path::Combine(FabricConstants::FabricEtcConfigPath, name);
    try
    {
        FileWriter fileWriter;
        auto error = fileWriter.TryOpen(pathToConfigSetting);
        if (!error.IsSuccess())
        {
            return ErrorCodeValue::OperationFailed;
        }

        std::string result;
        StringUtility::UnicodeToAnsi(value, result);
        fileWriter << result;
    }
    catch (std::exception const&)
    {
        return ErrorCodeValue::OperationFailed;
    }

    return ErrorCodeValue::Success;
}

ErrorCode FabricEnvironment::SetEtcConfigValue(const std::wstring & name, std::uint32_t value)
{
    return SetEtcConfigValue(name, wformatString("{0}", value));
}

ErrorCode FabricEnvironment::GetEtcConfigValue(const std::wstring & name, ErrorCode valueNotFound, /* [out] */ std::wstring & value)
{
    std::wstring pathToConfigSetting = Path::Combine(FabricConstants::FabricEtcConfigPath, name);
    if (!File::Exists(pathToConfigSetting))
    {
        return valueNotFound;
    }

    try
    {
        File fileReader;
        auto error = fileReader.TryOpen(pathToConfigSetting, Common::FileMode::Open, Common::FileAccess::Read, Common::FileShare::Read);
        if (!error.IsSuccess())
        {
            return valueNotFound;
        }

        std::int64_t fileSize = fileReader.size();
        std::size_t size = static_cast<std::size_t>(fileSize);

        std::string text;
        text.resize(size);
        fileReader.Read(&text[0], static_cast<int>(size));
        fileReader.Close();

        StringWriter(value).Write(text);
    }
    catch (std::exception const&)
    {
        return valueNotFound;
    }

    return Environment::Expand(value, value);
}

ErrorCode FabricEnvironment::GetEtcConfigValue(const std::wstring & name, ErrorCode valueNotFound, /* [out] */ std::uint32_t & value)
{
    std::wstring stringValue;
    auto err = GetEtcConfigValue(name, valueNotFound, stringValue);
    if (!err.IsSuccess())
    {
        return err;
    }

    auto text = StringUtility::Utf16ToUtf8(stringValue);
    value = static_cast<std::uint32_t>(std::strtoul(text.c_str(), nullptr, 0));

    return ErrorCode::Success();
}

ErrorCode FabricEnvironment::GetRegistryKeyHelper(RegistryKey & regKey, const std::wstring & name, ErrorCode valueNotFound, /* [out] */ std::wstring & value)
{
    if (!regKey.IsValid)
    {
        return valueNotFound;
    }

    if (!regKey.GetValue(name, value))
    {
        return valueNotFound;
    }

    return Environment::Expand(value, value);
}

ErrorCode FabricEnvironment::GetRegistryKeyHelper(RegistryKey & regKey, const std::wstring & name, ErrorCode valueNotFound, /* [out] */ std::uint32_t & value)
{
    if (!regKey.IsValid)
    {
        return valueNotFound;
    }

    if (!regKey.GetValue(name, value))
    {
        return valueNotFound;
    }

    return ErrorCodeValue::Success;
}

ErrorCode FabricEnvironment::SetFabricRoot(const std::wstring & fabricRoot)
{
    return SetFabricRoot(fabricRoot, nullptr);
}

ErrorCode FabricEnvironment::SetFabricRoot(const std::wstring & fabricRoot, wchar_t const * machineName)
{
    return SetRegistryKeyHelper(FabricConstants::FabricRootRegKeyName, fabricRoot, machineName);
}

ErrorCode FabricEnvironment::SetFabricBinRoot(const std::wstring & fabricBinRoot)
{
    return SetFabricBinRoot(fabricBinRoot, nullptr);
}

ErrorCode FabricEnvironment::SetFabricBinRoot(const std::wstring & fabricBinRoot, wchar_t const * machineName)
{
    return SetRegistryKeyHelper(FabricConstants::FabricBinRootRegKeyName, fabricBinRoot, machineName);
}

ErrorCode FabricEnvironment::SetFabricCodePath(const std::wstring & fabricCodePath)
{
    return SetFabricCodePath(fabricCodePath, nullptr);
}

ErrorCode FabricEnvironment::SetFabricCodePath(const std::wstring & fabricCodePath, wchar_t const * machineName)
{
    return SetRegistryKeyHelper(FabricConstants::FabricCodePathRegKeyName, fabricCodePath, machineName);
}

ErrorCode FabricEnvironment::SetFabricDataRoot(const std::wstring & fabricDataRoot)
{
    return SetFabricDataRoot(fabricDataRoot, nullptr);
}

ErrorCode FabricEnvironment::SetFabricDataRoot(const std::wstring & fabricDataRoot, wchar_t const * machineName)
{
    return SetRegistryKeyHelper(FabricConstants::FabricDataRootRegKeyName, fabricDataRoot, machineName);
}

ErrorCode FabricEnvironment::SetFabricLogRoot(const std::wstring & fabricLogRoot)
{
    return SetFabricLogRoot(fabricLogRoot, nullptr);
}

ErrorCode FabricEnvironment::SetFabricLogRoot(const std::wstring & fabricLogRoot, wchar_t const * machineName)
{
    return SetRegistryKeyHelper(FabricConstants::FabricLogRootRegKeyName, fabricLogRoot, machineName);
}

ErrorCode FabricEnvironment::SetEnableCircularTraceSession(bool enableCircularTraceSession, wchar_t const * machineName)
{
    return SetRegistryKeyHelper(FabricConstants::EnableCircularTraceSessionRegKeyName, enableCircularTraceSession, machineName);
}

ErrorCode FabricEnvironment::SetEnableUnsupportedPreviewFeatures(bool enableUnsupportedPreviewFeatures, wchar_t const * machineName)
{
    return SetRegistryKeyHelper(FabricConstants::EnableUnsupportedPreviewFeaturesRegKeyName, enableUnsupportedPreviewFeatures, machineName);
}

ErrorCode FabricEnvironment::GetEnableUnsupportedPreviewFeatures(bool & enableUnsupportedPreviewFeatures)
{
    // Default to false and ignore if not present
    std::uint32_t val = 0;
    auto err = GetRegistryKeyHelper(FabricConstants::EnableUnsupportedPreviewFeaturesRegKeyName, FabricConstants::EnableUnsupportedPreviewFeaturesRegKeyName, ErrorCodeValue::Success, nullptr, val);
    enableUnsupportedPreviewFeatures = val != 0;
    return err;
}

ErrorCode FabricEnvironment::SetIsSFVolumeDiskServiceEnabled(bool isSFVolumeDiskServiceEnabled, wchar_t const * machineName)
{
    return SetRegistryKeyHelper(FabricConstants::IsSFVolumeDiskServiceEnabledRegKeyName, isSFVolumeDiskServiceEnabled, machineName);
}

ErrorCode FabricEnvironment::GetIsSFVolumeDiskServiceEnabled(bool & isSFVolumeDiskServiceEnabled)
{
    // Default to false and ignore if not present
    std::uint32_t val = 0;
    auto err = GetRegistryKeyHelper(FabricConstants::IsSFVolumeDiskServiceEnabledRegKeyName, FabricConstants::IsSFVolumeDiskServiceEnabledRegKeyName, ErrorCodeValue::Success, nullptr, val);
    isSFVolumeDiskServiceEnabled = val != 0;
    return err;
}

#if defined(PLATFORM_UNIX)
ErrorCode FabricEnvironment::SetSfInstalledMoby(wchar_t const * fileContents)
{
    return SetRegistryKeyHelper(FabricConstants::SfInstalledMobyRegKeyName, fileContents, nullptr);
}
#endif

ErrorCode FabricEnvironment::SetRegistryKeyHelper(const std::wstring & name, const std::wstring & value, wchar_t const * machineName)
{
    if (machineName == nullptr || machineName[0] == 0)
    {
#if defined(PLATFORM_UNIX)
        return SetEtcConfigValue(name, value);
#else
        RegistryKey regKey(FabricConstants::FabricRegistryKeyPath, false);
        return SetRegistryKeyHelper(regKey, name, value);
#endif 
    }
    else
    {
#if defined(PLATFORM_UNIX)
        Assert::CodingError("Getting registry configuration from remote not supported in linux");
#else
        RegistryKey regKey(FabricConstants::FabricRegistryKeyPath, machineName, false);
        return SetRegistryKeyHelper(regKey, name, value);
#endif 
    }
}

ErrorCode FabricEnvironment::SetRegistryKeyHelper(const std::wstring & name, std::uint32_t value, wchar_t const * machineName)
{
    if (machineName == nullptr || machineName[0] == 0)
    {
#if defined(PLATFORM_UNIX)
        return SetEtcConfigValue(name, value);
#else
        RegistryKey regKey(FabricConstants::FabricRegistryKeyPath, false);
        return SetRegistryKeyHelper(regKey, name, value);
#endif 
    }
    else
    {
#if defined(PLATFORM_UNIX)
        Assert::CodingError("Getting registry configuration from remote not supported in linux");
#else
        RegistryKey regKey(FabricConstants::FabricRegistryKeyPath, machineName, false);
        return SetRegistryKeyHelper(regKey, name, value);
#endif 
    }
}

ErrorCode FabricEnvironment::SetRegistryKeyHelper(RegistryKey & regKey, const std::wstring & name, const std::wstring & value)
{
    if (regKey.IsValid)
    {
        if (regKey.SetValue(name, value))
        {
            return ErrorCodeValue::Success;
        }
    }
    return ErrorCode::FromWin32Error(regKey.Error);
}


ErrorCode FabricEnvironment::SetRegistryKeyHelper(RegistryKey & regKey, const std::wstring & name, std::uint32_t value)
{
    if (regKey.IsValid)
    {
        if (regKey.SetValue(name, value))
        {
            return ErrorCodeValue::Success;
        }
    }
    return ErrorCode::FromWin32Error(regKey.Error);
}

void FabricEnvironment::GetFabricTracesTestKeyword(/* [out] */ std::wstring & keyword)
{
    bool testKeywordEnvFound = Environment::GetEnvironmentVariable(L"FabricTracesTestKeyword", keyword, Common::NOTHROW());
    if (!testKeywordEnvFound)
    {
        keyword.clear();
    }
}