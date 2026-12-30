// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/ComPointerFwd.h"
#include "Common/Win32Types.h"
#include "api/definitions/ISharedLogSettingsResult.h"
#include "api/definitions/InterfacePointers.h"

struct IFabricCodePackageActivationContext;
struct IFabricConfigurationPackage;
struct IFabricSharedLogSettingsResult;

namespace TxnReplicator
{
    class KtlLoggerSharedLogSettings;
    typedef std::unique_ptr<KtlLoggerSharedLogSettings> KtlLoggerSharedLogSettingsUPtr;

    class KtlLoggerSharedLogSettings 
        : public Api::ISharedLogSettingsResult
        , public Common::ComponentRoot
    {
    public:
        static const Common::GlobalWString WindowsPathPrefix;
        static const Common::GlobalWString MockSharedLogPathForContainers;

    public:

        KtlLoggerSharedLogSettings(KtlLoggerSharedLogSettings const&);

        // Load settings from public API
        static Common::ErrorCode FromPublicApi(
            KTLLOGGER_SHARED_LOG_SETTINGS const &,
            KtlLoggerSharedLogSettingsUPtr &);

        void ToPublicApi(
            Common::ScopedHeap &,
            KTLLOGGER_SHARED_LOG_SETTINGS &) const override;

        static Common::ErrorCode FromConfig(
            SLConfigBase const &,
            KtlLoggerSharedLogSettingsUPtr &);

        // Factory method that loads the settings from configuration package.
        static Common::SfResult FromConfig(
            Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            std::wstring const & configurationPackageName,
            std::wstring const & sectionName,
            IFabricSharedLogSettingsResult ** sharedLogSettings);

        static Common::ErrorCode CreateForSystemService(
            SLConfigBase const &,
            std::wstring const & workingDirectory,
            std::wstring const & sharedLogDirectory,
            std::wstring const & sharedLogFilename,
            Common::Guid const & logId,
            KtlLoggerSharedLogSettingsUPtr &);

        static Api::ISharedLogSettingsResultPtr GetKeyValueStoreReplicaDefaultSettings(
            std::wstring const & workingDirectory,
            std::wstring const & sharedLogDirectory,
            std::wstring const & sharedLogFilename,
            Common::Guid const & sharedLogGuid);

        static Api::ISharedLogSettingsResultPtr GetDefaultReliableServiceSettings();

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

        // Define config properties
        DEFINE_SL_OVERRIDEABLE_CONFIG_PROPERTIES();

    private:

        KtlLoggerSharedLogSettings();

        static Common::ErrorCode ReadFromConfigurationPackage(
            Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            std::wstring const & sectionName,
            KtlLoggerSharedLogSettingsUPtr & output);

        static Common::ErrorCode GetSharedLogFullPath(
            std::wstring const & workingDirectory,
            std::wstring const & sharedLogDirectory,
            std::wstring const & sharedLogFilename,
            std::wstring & sharedLogPath);

        static void GetDefaultSettingsFromClusterConfig(
            KtlLoggerSharedLogSettings& ktlLoggerSharedLogSettings);

        static Common::ErrorCode MoveIfValid(
            KtlLoggerSharedLogSettingsUPtr && toBeValidated,
            KtlLoggerSharedLogSettingsUPtr & output);

        DEFINE_SL_PRIVATE_CONFIG_MEMBERS();
    };    
}
