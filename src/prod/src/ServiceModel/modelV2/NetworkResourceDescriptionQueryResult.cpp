//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include "Common/SizeEstimationMacros.h"
#include "ServiceModel/PublicFabricTypes.h"

import std;
import opensf.common.serialization;
import opensf.servicemodel.modelv2;

using namespace std;
using namespace Common;
using namespace ServiceModel;
using namespace ServiceModel::ModelV2;

INITIALIZE_SIZE_ESTIMATION(NetworkResourceDescriptionQueryResult)
INITIALIZE_SIZE_ESTIMATION(NetworkResourceDescriptionQueryResult::NetworkProperties)

NetworkResourceDescriptionQueryResult::NetworkProperties::NetworkProperties(
    FABRIC_NETWORK_TYPE networkType,
    wstring const & networkAddressPrefix,
    FABRIC_NETWORK_STATUS networkStatus)
    : networkType_(networkType)
    , networkAddressPrefix_(networkAddressPrefix)
    , networkStatus_(networkStatus)
{
}

NetworkResourceDescriptionQueryResult::NetworkResourceDescriptionQueryResult(
    wstring const & networkName,
    FABRIC_NETWORK_TYPE networkType,
    wstring const & networkAddressPrefix,
    FABRIC_NETWORK_STATUS networkStatus)
    : networkName_(networkName),
    properties_(networkType, networkAddressPrefix, networkStatus)
{
}
