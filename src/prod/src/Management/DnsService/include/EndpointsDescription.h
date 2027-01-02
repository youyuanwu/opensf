// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include "Common/Serializable.h"
import opensf.common.json;

namespace DNS
{
    class EndpointsDescription :
        public Common::IFabricJsonSerializable
    {
    public:
        EndpointsDescription() { };

        ~EndpointsDescription() { };

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.SimpleMap(L"Endpoints", Endpoints);
        }

    public:
        std::map<std::wstring, std::wstring> Endpoints;
    };
}
