// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "ServiceModel/ServiceEndpoints.h"

namespace SystemServices
{   
    class ExtractedEndpointList
    {
    public:
        static bool FromString(std::wstring const& serializedString, /* [out] */ ExtractedEndpointList & extractedEndpointList);

        bool GetFirstEndpoint(/* [out] */ std::wstring & firstEndpoint) const;
        
    private:
        ServiceModel::ServiceEndpoints endpoints_;
    };
}
