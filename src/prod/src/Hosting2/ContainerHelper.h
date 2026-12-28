// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace Hosting2
{
    class ContainerHelper
    {
        DENY_COPY(ContainerHelper)

    public:
        static ContainerHelper & GetContainerHelper();
        ~ContainerHelper();
        Common::ErrorCode GetCurrentOsBuildNumber(std::wstring & os);
        Common::ErrorCode GetContainerImageName(ServiceModel::ImageOverridesDescription const& images, std::wstring & imageName);
        void MarkContainerLogFolder(
            std::wstring const & appServiceId,
            bool forProcessing = false,
            bool markAllDirectories = false);

    private:
        ContainerHelper();
        Common::ErrorCode GetContainerLogRoot(std::wstring & containerLogRoot);

    private:
        std::wstring osBuildNumber_;
        bool isInitialized_;
        Common::RwLock lock_;
    };
}
