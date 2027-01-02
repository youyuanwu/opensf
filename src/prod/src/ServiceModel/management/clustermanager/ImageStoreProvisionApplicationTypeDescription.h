// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace ClusterManager
    {    
        class ImageStoreProvisionApplicationTypeDescription
            : public ProvisionApplicationTypeDescriptionBase
        {
            DENY_COPY(ImageStoreProvisionApplicationTypeDescription)
        
        public:
            ImageStoreProvisionApplicationTypeDescription();
            
            ImageStoreProvisionApplicationTypeDescription(ImageStoreProvisionApplicationTypeDescription && other) = default;
            ImageStoreProvisionApplicationTypeDescription & operator = (ImageStoreProvisionApplicationTypeDescription && other) = default;
            
            virtual ~ImageStoreProvisionApplicationTypeDescription();

            __declspec(property(get=get_AppTypeBuildPath)) std::wstring const & ApplicationTypeBuildPath;
            std::wstring const & get_AppTypeBuildPath() const { return appTypeBuildPath_; }

            __declspec(property(get = get_ApplicationPackageCleanupPolicy)) ApplicationPackageCleanupPolicy::Enum ApplicationPackageCleanupPolicy;
            ApplicationPackageCleanupPolicy::Enum get_ApplicationPackageCleanupPolicy() const { return applicationPackageCleanupPolicy_; }

            std::wstring TakeAppTypeBuildPath() { return std::move(appTypeBuildPath_); }

            Common::ErrorCode FromPublicApi(FABRIC_PROVISION_APPLICATION_TYPE_DESCRIPTION const & publicDescription);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:
            std::wstring appTypeBuildPath_;
            ApplicationPackageCleanupPolicy::Enum applicationPackageCleanupPolicy_;

        public:
            static constexpr auto json_fields = std::tuple_cat(json_base_fields,
                std::tuple{
                    "ApplicationTypeBuildPath", &ImageStoreProvisionApplicationTypeDescription::appTypeBuildPath_,
                    "ApplicationPackageCleanupPolicy", Common::JsonWireMember<&ImageStoreProvisionApplicationTypeDescription::applicationPackageCleanupPolicy_>{}});
        };

        DEFINE_PROVISION_APPLICATION_TYPE_ACTIVATOR(ImageStoreProvisionApplicationTypeDescription, FABRIC_PROVISION_APPLICATION_TYPE_KIND_IMAGE_STORE_PATH)
    }
}
