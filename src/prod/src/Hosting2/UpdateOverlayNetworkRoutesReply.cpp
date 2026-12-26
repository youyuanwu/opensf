// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ErrorCode.h"

import std;
import opensf.common.formatting;
import opensf.hosting.ipc;

using namespace std;
using namespace Common;
using namespace Hosting2;

UpdateOverlayNetworkRoutesReply::UpdateOverlayNetworkRoutesReply(
    std::wstring const & networkName,
    std::wstring const & nodeIpAddress,
    Common::ErrorCode const & error) :
    networkName_(networkName),
    nodeIpAddress_(nodeIpAddress),
    error_(error)
{
}

UpdateOverlayNetworkRoutesReply::~UpdateOverlayNetworkRoutesReply()
{
}

void UpdateOverlayNetworkRoutesReply::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("UpdateOverlayNetworkRoutesReply { ");
    w.Write("NetworkName = {0} ", networkName_);
    w.Write("NodeIpAddres = {0} ", nodeIpAddress_);
    w.Write("Error = {0} ", error_);
    w.Write("}");
}
