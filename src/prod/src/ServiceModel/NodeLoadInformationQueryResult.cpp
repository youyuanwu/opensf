// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.json;
import opensf.common.strings;
import opensf.fabrictypes;
import opensf.servicemodel.query;

using namespace std;
using namespace Common;
using namespace ServiceModel;

NodeLoadInformationQueryResult::NodeLoadInformationQueryResult()
{
}

NodeLoadInformationQueryResult::NodeLoadInformationQueryResult(
    std::wstring const & nodeName,
    std::vector<ServiceModel::NodeLoadMetricInformation> && nodeLoadMetricInformation):
    nodeName_(nodeName),
    nodeLoadMetricInformation_(move(nodeLoadMetricInformation))
{
}

void NodeLoadInformationQueryResult::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_NODE_LOAD_INFORMATION & publicNodeLoadInformationQueryResult) const
{
    publicNodeLoadInformationQueryResult.NodeName = heap.AddString(nodeName_);
    auto nodeLoadMetricInformationList = heap.AddItem<::FABRIC_NODE_LOAD_METRIC_INFORMATION_LIST>();
    nodeLoadMetricInformationList->Count = static_cast<Common::Win32ULong>(nodeLoadMetricInformation_.size());
    auto nodeLoadMetricInformationArray = heap.AddArray<FABRIC_NODE_LOAD_METRIC_INFORMATION>(nodeLoadMetricInformation_.size());
    int i = 0;

    for (auto iter = nodeLoadMetricInformation_.begin(); iter != nodeLoadMetricInformation_.end(); ++iter)
    {
        iter->ToPublicApi(heap, nodeLoadMetricInformationArray[i]);
        i++;
    }

    nodeLoadMetricInformationList->Items = nodeLoadMetricInformationArray.GetRawArray();
    publicNodeLoadInformationQueryResult.NodeLoadMetricInformation = nodeLoadMetricInformationList.GetRawPointer();

    publicNodeLoadInformationQueryResult.Reserved = nullptr;
}

ErrorCode NodeLoadInformationQueryResult::FromPublicApi(/* [in] */ FABRIC_NODE_LOAD_INFORMATION const& publicQueryResult)
{    
    auto hr = StringUtility::LpcwstrToWstring(publicQueryResult.NodeName, false, nodeName_);
    if (hr < 0) { return ErrorCode::FromHResult(hr); }

    FABRIC_NODE_LOAD_METRIC_INFORMATION_LIST const & nodeLoadMetricInformationList = *(FABRIC_NODE_LOAD_METRIC_INFORMATION_LIST *) publicQueryResult.NodeLoadMetricInformation;
    nodeLoadMetricInformation_.clear();
    auto item = (FABRIC_NODE_LOAD_METRIC_INFORMATION *)nodeLoadMetricInformationList.Items;

    for(unsigned int i=0; i!= nodeLoadMetricInformationList.Count; ++i)
    {
        ServiceModel::NodeLoadMetricInformation nodeLoadMetricInformation;
        nodeLoadMetricInformation.FromPublicApi(*(item+i));
        nodeLoadMetricInformation_.push_back(nodeLoadMetricInformation);
    }

    return ErrorCode::Success();
}

void NodeLoadInformationQueryResult::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring NodeLoadInformationQueryResult::ToString() const
{    
    wstring objectString;
    auto error = opensf::serialize_json(const_cast<NodeLoadInformationQueryResult&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return wstring();
    }

    return objectString;
}
