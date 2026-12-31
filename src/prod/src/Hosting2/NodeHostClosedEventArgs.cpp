// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TextWriter.h"
#include "Hosting2/NodeHostClosedEventArgs.h"

import std;
import opensf.common.formatting;

using namespace Common;
using namespace Hosting2;

NodeHostProcessClosedEventArgs::NodeHostProcessClosedEventArgs(std::wstring const & nodeId, std::wstring const & detectedByHostId)
    : nodeId_(nodeId),
      hostId_(detectedByHostId)
{
}

NodeHostProcessClosedEventArgs::NodeHostProcessClosedEventArgs(NodeHostProcessClosedEventArgs const & other)
    : nodeId_(other.nodeId_),
      hostId_(other.hostId_)
{
}

NodeHostProcessClosedEventArgs::NodeHostProcessClosedEventArgs(NodeHostProcessClosedEventArgs && other)
    : nodeId_(std::move(other.nodeId_)),
      hostId_(std::move(other.hostId_))
{
}

NodeHostProcessClosedEventArgs const & NodeHostProcessClosedEventArgs::operator = (NodeHostProcessClosedEventArgs const & other)
{
    if (this != &other)
    {
        this->nodeId_ = other.nodeId_;
        this->hostId_ = other.hostId_;
    }

    return *this;
}

NodeHostProcessClosedEventArgs const & NodeHostProcessClosedEventArgs::operator = (NodeHostProcessClosedEventArgs && other)
{
    if (this != &other)
    {
        this->nodeId_ = std::move(other.nodeId_);
        this->hostId_ = std::move(other.hostId_);
    }

    return *this;
}

void NodeHostProcessClosedEventArgs::WriteTo(TextWriter& w, FormatOptions const&) const
{
    w.Write("NodeHostProcessClosedEventArgs { ");
    w.Write("NodeId = {0}", NodeId);
    w.Write("DetectedByHostId = {0}", DetectedByHostId);
    w.Write("}");
}
