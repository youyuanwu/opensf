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

NetworkApplicationQueryResult::NetworkApplicationQueryResult()
    : applicationName_()
{
}

NetworkApplicationQueryResult::NetworkApplicationQueryResult(std::wstring const & applicationName)
    : applicationName_(applicationName)
{
}

NetworkApplicationQueryResult::NetworkApplicationQueryResult(NetworkApplicationQueryResult && other)
    : applicationName_(move(other.applicationName_))
{
}

NetworkApplicationQueryResult const & NetworkApplicationQueryResult::operator = (NetworkApplicationQueryResult && other)
{
    if (this != &other)
    {
        applicationName_ = move(other.applicationName_);
    }

    return *this;
}

Common::ErrorCode NetworkApplicationQueryResult::FromPublicApi(/* [in] */ FABRIC_NETWORK_APPLICATION_QUERY_RESULT_ITEM const &networkApplicationQueryResult)
{    
    return ErrorCode::FromHResult(StringUtility::LpcwstrToWstring(networkApplicationQueryResult.ApplicationName, false, applicationName_));
}

void NetworkApplicationQueryResult::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_NETWORK_APPLICATION_QUERY_RESULT_ITEM & publicNetworkApplicationQueryResult) const
{
    publicNetworkApplicationQueryResult.ApplicationName = heap.AddString(applicationName_);
    publicNetworkApplicationQueryResult.Reserved = nullptr;
}
