// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "NodeTypes.h"
#include "Node.h"

import std;
import opensf.common.formatting;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;

GlobalWString const Node::FormatHeader = make_global<std::wstring>(L"NodeId NodeName");

Node::Node(NodeDescription && nodeDescription)
    : nodeDescription_(std::move(nodeDescription)),
    nodeImages_()
{
}

Node::Node(Node const& other)
    : nodeDescription_(other.NodeDescriptionObj),
    nodeImages_(other.nodeImages_)
{
}

Node::Node(Node && other)
    : nodeDescription_(std::move(other.nodeDescription_)),
    nodeImages_(std::move(other.nodeImages_))
{
}

void Node::UpdateDescription(NodeDescription && description)
{
    nodeDescription_ = std::move(description);
}

void Node::UpdateNodeImages(std::vector<std::wstring>&& images)
{
    nodeImages_ = std::move(images);
}

void Node::WriteTo(TextWriter& writer, FormatOptions const&) const
{
    writer.Write("{0} {1}", nodeDescription_.NodeId, nodeDescription_.NodeName);
}

