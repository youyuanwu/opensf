// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

import opensf.fabrictypes;
#include "Common/CommonConfig.h"
#include "Common/ConfigEventSource.h"
#include "Common/MonitoredConfigSettingsConfigStore.h"
#include "Common/Path.h"
#include "ServiceModel/ServiceModelConfig.h"

export module opensf.servicemodel.configstores;
import std;

export namespace Common
{
    using ::Common::ConfigEventSource;
    using ::Common::ConfigSettingsConfigStore;
    using ::Common::MonitoredConfigSettingsConfigStore;
    using ::Common::Path;
}

export namespace ServiceModel
{
    using ::ServiceModel::ServiceModelConfig;
    class PackageConfigStore;
    using PackageConfigStoreSPtr = std::shared_ptr<PackageConfigStore>;

    // A configuration store implementation that is used by Fabric code and
    // it is based on the ServiceModel packaging format. It loads the configuration
    // settings from the config package declared in a ServicePackage.
    class PackageConfigStore : public Common::MonitoredConfigSettingsConfigStore
    {
        DENY_COPY(PackageConfigStore)

    public:
        PackageConfigStore(
            std::wstring const & servicePackageFileName,
            std::wstring const & configPackageName,
            ConfigSettingsConfigStore::Preprocessor const & preprocessor = nullptr);
        ~PackageConfigStore() override;

        static PackageConfigStoreSPtr Create(
            std::wstring const & servicePackageFileName,
            std::wstring const & configPackageName,
            ConfigSettingsConfigStore::Preprocessor const & preprocessor = nullptr);

    private:
        Common::ErrorCode LoadConfigSettings(/* [out] */ Common::ConfigSettings & settings) override;

        std::wstring const servicePackageFileName_;
        std::wstring const configPackageName_;
    };

    class FileXmlSettingsStore;
    using FileXmlSettingsStoreSPtr = std::shared_ptr<FileXmlSettingsStore>;

    class FileXmlSettingsStore : public Common::MonitoredConfigSettingsConfigStore
    {
        DENY_COPY(FileXmlSettingsStore)

    public:
        FileXmlSettingsStore(std::wstring const & fileName, ConfigSettingsConfigStore::Preprocessor const & preprocessor);
        ~FileXmlSettingsStore() override;

        static FileXmlSettingsStoreSPtr Create(
            std::wstring const & fileName,
            ConfigSettingsConfigStore::Preprocessor const & preprocessor = nullptr,
            bool doNotEnableChangeMonitoring = false);

    protected:
        Common::ErrorCode LoadConfigSettings(/* [out] */ Common::ConfigSettings & settings) override;

    private:
        std::wstring fileName_;
    };
}
