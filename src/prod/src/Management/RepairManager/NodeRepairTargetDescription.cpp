// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RepairTaskTypes.h"
#include "ServiceModel/StringList.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;
using namespace ServiceModel;
using namespace Management::RepairManager;

NodeRepairTargetDescription::NodeRepairTargetDescription()
    : RepairTargetDescriptionBase(RepairTargetKind::Node)
    , nodeList_()
{
}

NodeRepairTargetDescription::NodeRepairTargetDescription(NodeRepairTargetDescription const & other)
    : RepairTargetDescriptionBase(other)
    , nodeList_(other.nodeList_)
{
}

NodeRepairTargetDescription::NodeRepairTargetDescription(NodeRepairTargetDescription && other)
    : RepairTargetDescriptionBase(std::move(other))
    , nodeList_(std::move(other.nodeList_))
{
}

bool NodeRepairTargetDescription::operator == (RepairTargetDescriptionBase const & other) const
{
    if (!RepairTargetDescriptionBase::operator==(other))
    {
        return false;
    }

    auto & otherCasted = static_cast<NodeRepairTargetDescription const &>(other);
    return (nodeList_ == otherCasted.nodeList_);
}

ErrorCode NodeRepairTargetDescription::FromPublicApi(FABRIC_REPAIR_TARGET_DESCRIPTION const & publicDescription)
{
    auto publicNodeList = static_cast<FABRIC_STRING_LIST*>(publicDescription.Value);
    if (publicNodeList == nullptr) { return ErrorCodeValue::InvalidArgument; }

    std::vector<std::wstring> nodeList;

    for (Common::Win32ULong ix = 0; ix < publicNodeList->Count; ++ix)
    {
        std::wstring targetName;

        Common::SfResult hr = StringUtility::LpcwstrToWstring(publicNodeList->Items[ix], false, targetName);
        if (hr < 0) { return ErrorCode::FromHResult(hr); }

        nodeList.push_back(std::move(targetName));
    }

    nodeList_.swap(nodeList);

    return ErrorCode::Success();
}

void NodeRepairTargetDescription::ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_REPAIR_TARGET_DESCRIPTION & result) const
{
    auto publicNodeList = heap.AddItem<FABRIC_STRING_LIST>();
    StringList::ToPublicAPI(heap, nodeList_, publicNodeList);
    result.Kind = RepairTargetKind::ToPublicApi(kind_);
    result.Value = publicNodeList.GetRawPointer();
}

void NodeRepairTargetDescription::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write("NodeRepairTargetDescription[nodeList = {0}]", nodeList_);
}

bool NodeRepairTargetDescription::IsValid() const
{
    // List may be zero-length, but elements must be non-empty
    for (auto it = nodeList_.begin(); it != nodeList_.end(); ++it)
    {
        if (it->empty())
        {
            return false;
        }
    }

    return true;
}

RepairTargetDescriptionBaseSPtr NodeRepairTargetDescription::Clone() const
{
    return std::make_shared<NodeRepairTargetDescription>(*this);
}
