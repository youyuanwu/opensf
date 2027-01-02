// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "ExtractedEndpointList.h"

import std;
import opensf.common.error;
import opensf.common.tracing;

using namespace Common;
using namespace SystemServices;

StringLiteral const TraceComponent("ExtractedEndpointList");

bool ExtractedEndpointList::FromString(std::wstring const& serializedString, ExtractedEndpointList & extractedEndpointList)
{
    auto error = extractedEndpointList.endpoints_.FromJsonString(serializedString);
    if (!error.IsSuccess())
    {      
        std::wstring errorMessage = wformatString("Could not parse service location '{0}'", error);
        Trace.WriteError(  
            TraceComponent,
            "{0}",
            errorMessage);
        Assert::TestAssert(
            "{0}",
            errorMessage);
              
        return false;
    } 

    return true;
}

bool ExtractedEndpointList::GetFirstEndpoint(std::wstring & firstEndpoint) const
{
    if (endpoints_.Endpoints.empty())
    {   
        return false;
    }

    firstEndpoint = endpoints_.Endpoints.begin()->second;
    return true;
}


