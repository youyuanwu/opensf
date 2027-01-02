// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace FabricTypeHost
{

    class EndpointsDescription
        : public Common::IFabricJsonSerializable
    {
    public:
        EndpointsDescription();

        ~EndpointsDescription();

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.SimpleMap(EndpointsDescription::EndpointsParameter, Endpoints);
        }

    public:
        std::map<std::wstring, std::wstring> Endpoints;
        static Common::WStringLiteral const EndpointsParameter;
    };
}
