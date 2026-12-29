// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "data/utilities/UtilityBase.h"
#include "data/utilities/OperationData.h"
#include "StateProviderInfo.h"

import std;

using namespace TxnReplicator;

StateProviderInfo::StateProviderInfo() noexcept
    : typeName_()
    , name_()
    , initializationParameters_()
{
}

StateProviderInfo::StateProviderInfo(
    KString const & typeName,
    KUri const & name,
    Data::Utilities::OperationData const * const initializationParameters) noexcept
    : typeName_(&typeName)
    , name_(&name)
    , initializationParameters_(initializationParameters)
{
}

StateProviderInfo::~StateProviderInfo()
{
}
