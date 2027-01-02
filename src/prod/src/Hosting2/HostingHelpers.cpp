//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

module;

#include "Common/AssertWF.h"
#include "Common/FormatHandler.h"
#include "Common/StringLiteral.h"

module opensf.hosting.guest;

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.hosting.endpoints;
import opensf.json;
import opensf.servicemodel.hosting;

using namespace Common;
using namespace ServiceModel;
using namespace Hosting2;

StringLiteral const TraceType("EndpointsHelper");

ErrorCode EndpointsHelper::ConvertToJsonString(
    std::wstring const & serviceInfo,
    std::vector<EndpointDescription> const & endpointDescriptions,
    /* [out] */ std::wstring & endpointsJsonString)
{
    if (endpointDescriptions.size() == 0)
    {
        return ErrorCodeValue::Success;
    }

    GuestEndpoints endpointsJsonWrapper;

    for (auto const & endpoint : endpointDescriptions)
    {
        if (endpoint.IpAddressOrFqdn.empty())
        {
            WriteError(
                TraceType, 
                "{0}. IpAddressOrFqdn is empty for endpoint resource={1}",
                serviceInfo,
                endpoint.Name);
            
            ASSERT_IF(true, "IpAddressOrFqdn is empty for endpoint resource={0}", endpoint.Name);
        }

        std::wstring listenerAddress;

        if (endpoint.UriScheme.empty())
        {
            listenerAddress = wformatString("{0}:{1}", endpoint.IpAddressOrFqdn, endpoint.Port);
        }
        else
        {
            listenerAddress = wformatString(
                "{0}://{1}:{2}/{3}", endpoint.UriScheme, endpoint.IpAddressOrFqdn, endpoint.Port, endpoint.PathSuffix);
        }

        WriteInfo(
            TraceType,
            "ConvertToJsonString(): {0}. EndpointName={1}, ListenerAddress={2}.",
            serviceInfo,
            endpoint.Name,
            listenerAddress);

        endpointsJsonWrapper.Endpoints.emplace(endpoint.Name, std::move(listenerAddress));
    }

    auto json = opensf::json::write_legacy_utf16(endpointsJsonWrapper);
    if (!json) { return ErrorCodeValue::SerializationError; }
    endpointsJsonString = std::move(*json);

    WriteInfo(
        TraceType,
        "ConvertToJsonString(): {0}. EndpointsJsonString=[{1}].",
        serviceInfo,
        endpointsJsonString);

    return ErrorCode::Success();
}

std::wstring HelperUtilities::GetSecondaryCodePackageEventName(ServicePackageInstanceIdentifier const & servicePackageId, bool forPrimary, bool completionEventName)
{
    auto uniqueId = servicePackageId.PublicActivationId;
    if (uniqueId.empty())
    {
        uniqueId = wformatString("{0}_{1}",servicePackageId.ApplicationId.ToString(), servicePackageId.ServicePackageName);
    }
    std::wstring eventName;
    if (forPrimary)
    {
        eventName = wformatString("{0}_{1}_Activate", L"SF", uniqueId);
    }
    else
    {
        eventName = wformatString("{0}_{1}_Deactivate", L"SF", uniqueId);
    }
    if (completionEventName)
    {
        return wformatString("{0}_Completed", eventName);
    }
    return eventName;
}