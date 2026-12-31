// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Federation/SiteNodeImports.h"
#include "Federation/SiteNodeHelper.h"

import std;
import opensf.common.formatting;

using namespace Federation;
using namespace Transport;
using namespace Common;
using namespace FederationUnitTests;

std::wstring SiteNodeHelper::GetLoopbackAddress()
{
    return L"127.0.0.1";
}

std::wstring SiteNodeHelper::GetFederationPort()
{
    std::uint16_t basePort = 0;
    TestPortHelper::GetPorts(1, basePort);

    std::wstring portString;
    StringWriter(portString).Write(basePort);
    return portString;
}

std::wstring SiteNodeHelper::GetLeaseAgentPort()
{
    std::uint16_t basePort = 0;
    TestPortHelper::GetPorts(1, basePort);

    std::wstring portString;
    StringWriter(portString).Write(basePort);
    return portString;
}

std::wstring SiteNodeHelper::BuildAddress(std::wstring hostname, std::wstring port)
{
    std::wstring addr = hostname;
    addr.append(L":");
    addr.append(port);

    return addr;
}

SiteNodeSPtr SiteNodeHelper::CreateSiteNode(NodeId nodeId, std::wstring host, std::wstring port)
{
    std::wstring addr = BuildAddress(host, port);
    std::wstring laAddr = BuildAddress(host, GetLeaseAgentPort());
    NodeConfig config = NodeConfig(nodeId, addr, laAddr, GetWorkingDir());
    return SiteNode::Create(config, *FabricCodeVersion::Default, nullptr);
}

SiteNodeSPtr SiteNodeHelper::CreateSiteNode(NodeId nodeId)
{
    std::wstring  port = GetFederationPort();
    std::wstring host = GetLoopbackAddress();
    return SiteNodeHelper::CreateSiteNode(nodeId, host, port);
}

std::wstring SiteNodeHelper::GetWorkingDir()
{
    std::wstring workingDir = L".\\Federation.Test\\Data";
    if(!Directory::Exists(workingDir))
    {
        Directory::Create(workingDir);
    }

    return workingDir;
}

std::wstring SiteNodeHelper::GetTicketFilePath(Federation::NodeId nodeId)
{
    return Path::Combine(GetWorkingDir(), nodeId.ToString() + L".tkt");
}

void SiteNodeHelper::DeleteTicketFile(Federation::NodeId nodeId)
{
    File::Delete(GetTicketFilePath(nodeId), false);
}
