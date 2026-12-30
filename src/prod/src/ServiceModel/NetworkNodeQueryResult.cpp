// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"

import std;
import opensf.common.error;
import opensf.common.strings;
import opensf.fabrictypes;
import opensf.servicemodel.query;

using namespace std;
using namespace Common;
using namespace ServiceModel;

NetworkNodeQueryResult::NetworkNodeQueryResult()
    : nodeName_()
{
}

NetworkNodeQueryResult::NetworkNodeQueryResult(std::wstring const & nodeName)
    : nodeName_(nodeName)
{
}

NetworkNodeQueryResult::NetworkNodeQueryResult(NetworkNodeQueryResult && other)
    : nodeName_(move(other.nodeName_))
{
}

NetworkNodeQueryResult const & NetworkNodeQueryResult::operator = (NetworkNodeQueryResult && other)
{
    if (this != &other)
    {
        nodeName_ = move(other.nodeName_);
    }

    return *this;
}

Common::ErrorCode NetworkNodeQueryResult::FromPublicApi(/* [in] */ FABRIC_NETWORK_NODE_QUERY_RESULT_ITEM const &networkNodeQueryResult)
{    
    return ErrorCode::FromHResult(StringUtility::LpcwstrToWstring(networkNodeQueryResult.NodeName, false, nodeName_));
}

void NetworkNodeQueryResult::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_NETWORK_NODE_QUERY_RESULT_ITEM & publicNetworkNodeQueryResult) const
{
    publicNetworkNodeQueryResult.NodeName = heap.AddString(nodeName_);
    publicNetworkNodeQueryResult.Reserved = nullptr;
}
