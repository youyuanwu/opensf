// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/ConfigSettings.h"
#include "Common/ConfigStore.h"
#include "Common/RwLock.h"

export module opensf.fabriccommon.configloader;
import std;

import opensf.fabriccommon.internal;
import opensf.win32.scalars;

export namespace Common
{
    class ConfigLoader
    {
        DENY_COPY(ConfigLoader)

    public:
        ConfigLoader();
        ~ConfigLoader();

        static ConfigLoader & GetConfigLoader();

        static HRESULT FabricGetConfigStore(
            HMODULE dllModule,
            /* [in] */ IID const & riid,
            /* [in][optional] */ IFabricConfigStoreUpdateHandler *updateHandler,
            /* [out, retval] */ void ** configStore);

        static HRESULT FabricGetConfigStoreEnvironmentVariable(
            /* [out][nullable_result] */ IFabricStringResult **envVariableName,
            /* [out][nullable_result] */ IFabricStringResult **envVariableValue);

    private:
        ConfigStoreSPtr FabricGetConfigStore(HMODULE dllModule);
        ErrorCode CreateConfigStore_CallerHoldsLock(HMODULE dllModule);
        void FabricGetConfigStoreEnvironmentVariable(/* [out] */ std::wstring & envVariableName, /* [out] */ std::wstring & envVariableValue);

        static void MakeAbsolute(std::wstring & storeLocation);

        static void ProcessFabricConfigSettings(Common::ConfigSettings & settings);
        static void GetNodeIdGeneratorConfig(Common::ConfigSettings & settings, std::wstring & rolesForWhichToUseV1NodeIdGenerator, bool & useV2NodeIdGenerator, std::wstring & nodeIdGeneratorVersion);
        static Common::ErrorCode GenerateNodeIds(Common::ConfigSettings & configSettings);
        static Common::ErrorCode ReplaceIPAddresses(Common::ConfigSettings & configSettings);
        static Common::ErrorCode ReplaceIPAddress(
            /* [in][out] */ std::wstring & ipv4Address,
            /* [in][out] */ std::wstring & ipv6Address,
            std::wstring const & input,
            /* [out] */ std::wstring & output);
        static void ReplaceSpecifiedAddressOrFQDN(
            std::wstring const & ipAddressOrFQDN,
            std::wstring const & input, 
            /* [out] */ std::wstring & output);
        static Common::ErrorCode GetIPv4Address(/* [out] */ std::wstring & ipv4Address);
        static Common::ErrorCode GetIPv6Address(/* [out] */ std::wstring & ipv6Address);
        static std::wstring GetIPAddressOrFQDN(Common::ConfigSettings & configSettings);

    private:
        Common::ExclusiveLock lock_;
        Common::ConfigStoreSPtr store_;
        std::wstring storeEnvironmentVariableName_;
        std::wstring storeEnvironmentVariableValue_;
    };
}
