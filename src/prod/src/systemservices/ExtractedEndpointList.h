// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>

namespace SystemServices
{   
    class ExtractedEndpointList : public Common::IFabricJsonSerializable
    {
    public:
        ExtractedEndpointList();       

        static bool FromString(std::wstring const& serializedString, /* [out] */ ExtractedEndpointList & extractedEndpointList);

        bool GetFirstEndpoint(/* [out] */ std::wstring & firstEndpoint) const;
        
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"Endpoints", endPointList_);
        }

        std::map<std::wstring, std::wstring> endPointList_;
    };
}
