// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.formatting;
import opensf.hosting.ipc;

using namespace Common;
using namespace Hosting2;

ConfigureCrashDumpRequest::ConfigureCrashDumpRequest() 
    : enable_(),
    nodeId_(),
    servicePackageId_(),
    exeNames_()
{
}

ConfigureCrashDumpRequest::ConfigureCrashDumpRequest(
    bool enable,
    std::wstring const & nodeId,
    std::wstring const & servicePackageId,
    std::vector<std::wstring> const & exeNames)
    : enable_(enable),
    nodeId_(nodeId),
    servicePackageId_(servicePackageId),
    exeNames_(exeNames)
{
}

void ConfigureCrashDumpRequest::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("ConfigureCrashDumpRequest { ");
    w.Write("Enable = {0}", enable_);
    w.Write("NodeId = {0}", nodeId_);
    w.Write("ServicePackageId = {0}", servicePackageId_);
    w.Write("ExeNames = {0}", exeNames_);
    w.Write("}");
}
