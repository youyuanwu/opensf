// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StringLiteral.h"

import std;
import opensf.common.tracing;
import opensf.hosting.network;

using namespace Hosting2;
using namespace Common;

StringLiteral const TraceType_OverlayNetworkRoute("OverlayNetworkRoute");

OverlayNetworkRoute::OverlayNetworkRoute()
{
}

OverlayNetworkRoute::~OverlayNetworkRoute() 
{
    WriteInfo(TraceType_OverlayNetworkRoute, "Destructing OverlayNetworkRoute.");
}

OverlayNetworkRoute::OverlayNetworkRoute(
    std::wstring ipAddress,
    std::wstring macAddress,
    std::wstring nodeIpAddress) :
    ipAddress_(ipAddress),
    macAddress_(macAddress),
    nodeIpAddress_(nodeIpAddress)
{
}

void OverlayNetworkRoute::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("OverlayNetworkRoute { ");
    w.Write("IpAddress = {0} ", ipAddress_);
    w.Write("MacAddress = {0} ", macAddress_);
    w.Write("NodeIpAddress = {0} ", nodeIpAddress_);
    w.Write("}");
}