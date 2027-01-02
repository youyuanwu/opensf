// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>

namespace Common { class ErrorCode; }

namespace ServiceModel
{
    // <ContainerLogDriver><DriverOpts> element.
    struct ContainerLogDriverConfigDescription
        : public Serialization::FabricSerializable
    {
        Common::ErrorCode FromJsonString(std::wstring const & json);

        FABRIC_FIELDS_01(Config)

        std::map<std::wstring, std::wstring> Config;
    };
}
