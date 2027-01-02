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

StringLiteral const TraceType_OverlayNetworkRoutingInformation("OverlayNetworkRoutingInformation");

OverlayNetworkRoutingInformation::~OverlayNetworkRoutingInformation()
{
    WriteInfo(TraceType_OverlayNetworkRoutingInformation, "Destructing OverlayNetworkRoutingInformation.");
}

OverlayNetworkRoutingInformation::OverlayNetworkRoutingInformation(
    std::wstring networkName,
    std::wstring nodeIpAddress,
    std::wstring instanceID,
    std::int64_t sequenceNumber,
    bool isDelta,
    std::vector<OverlayNetworkRouteSPtr> overlayNetworkRoutes) :
    networkName_(networkName),
    nodeIpAddress_(nodeIpAddress),
    instanceID_(instanceID),
    sequenceNumber_(sequenceNumber),
    isDelta_(isDelta),
    overlayNetworkRoutes_(overlayNetworkRoutes)
{
}

void OverlayNetworkRoutingInformation::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("OverlayNetworkRoutingInformation { ");
    w.Write("NetworkName = {0} ", networkName_);
    w.Write("NodeIpAddress = {0} ", nodeIpAddress_);
    w.Write("InstanceID = {0} ", instanceID_);
    w.Write("SequenceNumber = {0} ", sequenceNumber_);
    w.Write("IsDelta = {0} ", isDelta_);
    w.Write("NetworkDefinition = {0} ", overlayNetworkDefinition_);
    w.Write("NetworkRoutes = {0} ", overlayNetworkRoutes_);
    w.Write("}");
}

