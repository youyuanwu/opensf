// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "data/utilities/UtilityBase.h"
#include "data/utilities/OperationData.h"
#include "FactoryArguments.h"

import std;

using namespace Data;
using namespace Data::Utilities;
using namespace Data::StateManager;

FactoryArguments::FactoryArguments(
    /* [in] */ KUri const & name,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ KString const & typeName,
    /* [in] */ KGuid const & partitionId,
    /* [in] */ std::int64_t replicaId,
    /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters) noexcept
    : name_(&name)
    , stateProviderId_(stateProviderId)
    , typeName_(&typeName)
    , partitionId_(partitionId)
    , replicaId_(replicaId)
    , initializationParameters_(initializationParameters)
{
}

KUri::CSPtr FactoryArguments::get_Name() const { return name_; }

std::int64_t FactoryArguments::get_StateProviderId() const { return stateProviderId_; }

KString::CSPtr FactoryArguments::get_TypeName() const { return typeName_; }

KGuid FactoryArguments::get_PartitionId() const { return partitionId_; }

std::int64_t FactoryArguments::get_ReplicaId() const { return replicaId_; }

OperationData::CSPtr FactoryArguments::get_InitializationParameters() const { return initializationParameters_; }
