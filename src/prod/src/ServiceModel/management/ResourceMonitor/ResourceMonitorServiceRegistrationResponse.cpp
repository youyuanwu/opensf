// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.formatting;
import opensf.servicemodel.resourcemonitor;

using namespace std;
using namespace Common;
using namespace Management::ResourceMonitor;


ResourceMonitorServiceRegistrationResponse::ResourceMonitorServiceRegistrationResponse(std::wstring const & fabricHostAddress)
    : fabricHostAddress_(fabricHostAddress)
{
}

void ResourceMonitorServiceRegistrationResponse::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("ResourceMonitorServiceRegistrationResponse { ");
    w.Write("FabricHostAddress = {0}", fabricHostAddress_);
    w.Write("}");
}
