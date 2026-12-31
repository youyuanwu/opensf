// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Hosting2
{

    class DownloadContainerImagesRequest : public Serialization::FabricSerializable
    {
    public:
        DownloadContainerImagesRequest();
        DownloadContainerImagesRequest(
            std::vector<ContainerImageDescription> const & containerImages,
            std::int64_t timeoutTicks);
            
        __declspec(property(get = get_ContainerImages)) std::vector<ContainerImageDescription> const & Images;
        std::vector<ContainerImageDescription> const & get_ContainerImages() const { return containerImages_; }

        __declspec(property(get = get_TimeoutTicks)) std::int64_t TimeoutInTicks;
        std::int64_t get_TimeoutTicks() const { return timeoutTicks_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;
        
        FABRIC_FIELDS_02(containerImages_, timeoutTicks_);

    private:
        std::vector<ContainerImageDescription> containerImages_;
        std::int64_t timeoutTicks_;
    };
}
DEFINE_USER_ARRAY_UTILITY(Hosting2::DownloadContainerImagesRequest);
