// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MetadataTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::StateManager;

StateProviderInfoInternal::StateProviderInfoInternal() noexcept
    : KObject()
    , typeName_()
    , name_()
    , stateProviderId_()
    , stateProviderSPtr_()
{
    SetConstructorStatus(STATUS_SUCCESS);
}

StateProviderInfoInternal::StateProviderInfoInternal(
    /* [in] */ KString const & typeName,
    /* [in] */ KUri const & name,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ TxnReplicator::IStateProvider2 & stateProvider) noexcept
    : KObject()
    , typeName_(&typeName)
    , name_(&name)
    , stateProviderId_(stateProviderId)
    , stateProviderSPtr_(&stateProvider)
{
    SetConstructorStatus(STATUS_SUCCESS);
}

StateProviderInfoInternal::StateProviderInfoInternal(
    /* [in] */ StateProviderInfoInternal const & other) noexcept
    : StateProviderInfoInternal(*other.TypeName, *other.Name, other.StateProviderId, *other.StateProviderSPtr)
{
}

StateProviderInfoInternal& StateProviderInfoInternal::operator=(/* [in] */ StateProviderInfoInternal const & other) noexcept
{
    if (&other == this)
    {
        return *this;
    }

    typeName_ = other.TypeName;
    name_ = other.Name;
    stateProviderId_ = other.StateProviderId;
    stateProviderSPtr_ = other.StateProviderSPtr;

    return *this;
}

StateProviderInfoInternal::~StateProviderInfoInternal()
{
}
