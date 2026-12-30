// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <ComMethods.h>
#include <sal.h>
#include "Common/ConfigSettings.h"
#include "Common/ConfigStore.h"
#include "Common/RwLock.h"

export module opensf.fabriccommon.configloader;

import opensf.fabriccommon.internal;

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
            /* [in] */ REFIID riid,
            /* [in] */ IFabricConfigStoreUpdateHandler *updateHandler,
            /* [out, retval] */ void ** configStore);

        static HRESULT FabricGetConfigStoreEnvironmentVariable(
            /* [out] */ IFabricStringResult **envVariableName,
            /* [out] */ IFabricStringResult **envVariableValue);

    private:
        ConfigStoreSPtr FabricGetConfigStore(HMODULE dllModule);
        ErrorCode CreateConfigStore_CallerHoldsLock(HMODULE dllModule);
        void FabricGetConfigStoreEnvironmentVariable(std::wstring & envVariableName, std::wstring & envVariableValue);

        static void MakeAbsolute(std::wstring & storeLocation);

        static void ProcessFabricConfigSettings(Common::ConfigSettings & settings);
        static void GetNodeIdGeneratorConfig(Common::ConfigSettings & settings, std::wstring & rolesForWhichToUseV1NodeIdGenerator, bool & useV2NodeIdGenerator, std::wstring & nodeIdGeneratorVersion);
        static Common::ErrorCode GenerateNodeIds(Common::ConfigSettings & configSettings);
        static Common::ErrorCode ReplaceIPAddresses(Common::ConfigSettings & configSettings);
        static Common::ErrorCode ReplaceIPAddress(
            std::wstring & ipv4Address,
            std::wstring & ipv6Address,
            std::wstring const & input,
            std::wstring & output);
        static void ReplaceSpecifiedAddressOrFQDN(
            std::wstring const & ipAddressOrFQDN,
            std::wstring const & input, 
            std::wstring & output);
        static Common::ErrorCode GetIPv4Address(std::wstring & ipv4Address);
        static Common::ErrorCode GetIPv6Address(std::wstring & ipv6Address);
        static std::wstring GetIPAddressOrFQDN(Common::ConfigSettings & configSettings);

    private:
        Common::ExclusiveLock lock_;
        Common::ConfigStoreSPtr store_;
        std::wstring storeEnvironmentVariableName_;
        std::wstring storeEnvironmentVariableValue_;
    };
}
