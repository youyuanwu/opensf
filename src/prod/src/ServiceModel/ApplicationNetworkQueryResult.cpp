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

ApplicationNetworkQueryResult::ApplicationNetworkQueryResult()
    : networkName_()
{
}

ApplicationNetworkQueryResult::ApplicationNetworkQueryResult(std::wstring const & networkName)
    : networkName_(networkName)
{
}

ApplicationNetworkQueryResult::ApplicationNetworkQueryResult(ApplicationNetworkQueryResult && other)
    : networkName_(move(other.networkName_))
{
}

ApplicationNetworkQueryResult const & ApplicationNetworkQueryResult::operator = (ApplicationNetworkQueryResult && other)
{
    if (this != &other)
    {
        networkName_ = move(other.networkName_);
    }

    return *this;
}

Common::ErrorCode ApplicationNetworkQueryResult::FromPublicApi(/* [in] */ FABRIC_APPLICATION_NETWORK_QUERY_RESULT_ITEM const & applicationNetworkQueryResult)
{    
    return ErrorCode::FromHResult(StringUtility::LpcwstrToWstring(applicationNetworkQueryResult.NetworkName, false, networkName_));
}

void ApplicationNetworkQueryResult::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_APPLICATION_NETWORK_QUERY_RESULT_ITEM & publicApplicationNetworkQueryResult) const
{
    publicApplicationNetworkQueryResult.NetworkName = heap.AddString(networkName_);
    publicApplicationNetworkQueryResult.Reserved = nullptr;
}
