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
            /* [in] */ KTLLOGGER_SHARED_LOG_SETTINGS const &,
            /* [out] */ KtlLoggerSharedLogSettingsUPtr &);

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap &,
            /* [out] */ KTLLOGGER_SHARED_LOG_SETTINGS &) const override;

        static Common::ErrorCode FromConfig(
            /* [in] */ SLConfigBase const &,
            /* [out] */ KtlLoggerSharedLogSettingsUPtr &);

        // Factory method that loads the settings from configuration package.
        static Common::SfResult FromConfig(
            /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            /* [in] */ std::wstring const & configurationPackageName,
            /* [in] */ std::wstring const & sectionName,
            /* [out] */ IFabricSharedLogSettingsResult ** sharedLogSettings);

        static Common::ErrorCode CreateForSystemService(
            /* [in] */ SLConfigBase const &,
            std::wstring const & workingDirectory,
            std::wstring const & sharedLogDirectory,
            std::wstring const & sharedLogFilename,
            Common::Guid const & logId,
            /* [out] */ KtlLoggerSharedLogSettingsUPtr &);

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
            /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            /* [in] */ Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            /* [in] */ std::wstring const & sectionName,
            /* [out] */ KtlLoggerSharedLogSettingsUPtr & output);

        static Common::ErrorCode GetSharedLogFullPath(
            std::wstring const & workingDirectory,
            std::wstring const & sharedLogDirectory,
            std::wstring const & sharedLogFilename,
            /* [out] */ std::wstring & sharedLogPath);

        static void GetDefaultSettingsFromClusterConfig(
            /* [out] */ KtlLoggerSharedLogSettings& ktlLoggerSharedLogSettings);

        static Common::ErrorCode MoveIfValid(
            /* [in] */ KtlLoggerSharedLogSettingsUPtr && toBeValidated,
            /* [out] */ KtlLoggerSharedLogSettingsUPtr & output);

        DEFINE_SL_PRIVATE_CONFIG_MEMBERS();
    };    
}
