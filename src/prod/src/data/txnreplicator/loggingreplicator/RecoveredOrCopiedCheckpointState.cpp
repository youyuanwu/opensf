// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "data/utilities/UtilityBase.h"
#include "../logrecordlib/Constants.h"
#include "RecoveredOrCopiedCheckpointState.h"

import std;

using namespace ktl;
using namespace Data::LogRecordLib;
using namespace Data::LoggingReplicator;

RecoveredOrCopiedCheckpointState::RecoveredOrCopiedCheckpointState()
    : KObject()
    , KShared()
    , sequenceNumber_(Constants::InvalidLsn)
{
}

RecoveredOrCopiedCheckpointState::~RecoveredOrCopiedCheckpointState()
{
}
 
RecoveredOrCopiedCheckpointState::SPtr RecoveredOrCopiedCheckpointState::Create(/* [in] */ KAllocator & allocator)
{
    RecoveredOrCopiedCheckpointState * pointer = _new(LOGGINGREPLICATOR_TAG, allocator)RecoveredOrCopiedCheckpointState();

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return RecoveredOrCopiedCheckpointState::SPtr(pointer);
}

void RecoveredOrCopiedCheckpointState::Update(std::int64_t lsn)
{
    sequenceNumber_ = lsn;
}
