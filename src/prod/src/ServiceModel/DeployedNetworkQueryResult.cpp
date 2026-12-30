// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.strings;
import opensf.fabrictypes;
import opensf.servicemodel.query;

using namespace std;
using namespace Common;
using namespace ServiceModel;

DeployedNetworkQueryResult::DeployedNetworkQueryResult()
{
}

DeployedNetworkQueryResult::DeployedNetworkQueryResult(std::wstring const & networkName)
    : networkName_(networkName)
{
}

DeployedNetworkQueryResult::DeployedNetworkQueryResult(DeployedNetworkQueryResult && other)
    : networkName_(move(other.networkName_))
{
}

DeployedNetworkQueryResult const & DeployedNetworkQueryResult::operator = (DeployedNetworkQueryResult && other)
{
    if (this != &other)
    {
        networkName_ = move(other.networkName_);
    }

    return *this;
}

Common::ErrorCode DeployedNetworkQueryResult::FromPublicApi(/* [in] */ FABRIC_DEPLOYED_NETWORK_QUERY_RESULT_ITEM const & deployedNetworkQueryResult)
{    
    return ErrorCode::FromHResult(StringUtility::LpcwstrToWstring(deployedNetworkQueryResult.NetworkName, false, networkName_));
}

void DeployedNetworkQueryResult::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_DEPLOYED_NETWORK_QUERY_RESULT_ITEM & publicDeployedNetworkQueryResult) const
{
    publicDeployedNetworkQueryResult.NetworkName = heap.AddString(networkName_);
    publicDeployedNetworkQueryResult.Reserved = nullptr;
}

std::wstring DeployedNetworkQueryResult::ToString() const
{
    return wformatString(
        "NetworkName=[{0}]\n",
        networkName_);
}
