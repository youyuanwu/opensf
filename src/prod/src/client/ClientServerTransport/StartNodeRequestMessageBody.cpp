// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "NamingTcpMessageImports.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Naming;
using namespace ServiceModel;

namespace Naming
{
    StartNodeRequestMessageBody::StartNodeRequestMessageBody()
    : nodeName_(),
      instanceId_(),
      ipAddressOrFQDN_(),
      clusterConnectionPort_(0)
    {
    }

    StartNodeRequestMessageBody::StartNodeRequestMessageBody(
        std::wstring && nodeName,
        std::uint64_t instanceId,
        std::wstring && ipAddressOrFQDN,
        std::uint32_t clusterConnectionPort)
    : nodeName_(std::move(nodeName)),
      instanceId_(instanceId),
      ipAddressOrFQDN_(std::move(ipAddressOrFQDN)),
      clusterConnectionPort_(clusterConnectionPort)
    {
    }

    StartNodeRequestMessageBody::StartNodeRequestMessageBody(
        std::wstring const & nodeName,
        std::uint64_t instanceId,
        std::wstring const & ipAddressOrFQDN,
        std::uint32_t clusterConnectionPort)
    : nodeName_(nodeName),
      instanceId_(instanceId),
      ipAddressOrFQDN_(ipAddressOrFQDN),
      clusterConnectionPort_(clusterConnectionPort)
    {
    }

    StartNodeRequestMessageBody::StartNodeRequestMessageBody(StartNodeRequestMessageBody && other)
    : nodeName_(std::move(other.nodeName_)),
      instanceId_(instanceId_),
      ipAddressOrFQDN_(std::move(other.ipAddressOrFQDN_)),
      clusterConnectionPort_(other.clusterConnectionPort_)
    {
    }

    StartNodeRequestMessageBody & StartNodeRequestMessageBody::operator=(StartNodeRequestMessageBody && other)
    {
        if (this != &other)
        {
            nodeName_ = std::move(other.nodeName_);
            instanceId_ = other.instanceId_;
            ipAddressOrFQDN_ = std::move(other.ipAddressOrFQDN_);
            clusterConnectionPort_ = std::move(other.clusterConnectionPort_);
        }

        return *this;
    }
}

