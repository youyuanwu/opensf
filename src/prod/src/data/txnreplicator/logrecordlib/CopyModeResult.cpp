// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "RecordTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::LogRecordLib;
using namespace TxnReplicator;

CopyModeResult::CopyModeResult(
    /* [in] */ int copyMode,
    /* [in] */ FullCopyReason::Enum fullCopyReason,
    /* [in] */ SharedProgressVectorEntry const & sharedProgressVectorEntry,
    /* [in] */ std::int64_t sourceStartingLsn,
    /* [in] */ std::int64_t targetStartingLsn)
    : KObject()
    , copyMode_(copyMode)
    , fullCopyReason_(fullCopyReason)
    , sharedProgressVectorEntry_(sharedProgressVectorEntry)
    , sourceStartingLsn_(sourceStartingLsn)
    , targetStartingLsn_(targetStartingLsn)
{
}

CopyModeResult::CopyModeResult(/* [in] */ CopyModeResult const & other)
    : copyMode_(other.copyMode_)
    , fullCopyReason_(other.fullCopyReason_)
    , sharedProgressVectorEntry_(other.sharedProgressVectorEntry_)
    , sourceStartingLsn_(other.sourceStartingLsn_)
    , targetStartingLsn_(other.targetStartingLsn_)
{
}

CopyModeResult CopyModeResult::CreateCopyNoneResult(/* [in] */ SharedProgressVectorEntry const & sharedProgressVectorEntry)
{
    return CopyModeResult(
        CopyModeFlag::Enum::None,
        FullCopyReason::Enum::Invalid,
        sharedProgressVectorEntry,
        Constants::InvalidLsn,
        Constants::InvalidLsn);
}

CopyModeResult CopyModeResult::CreateFullCopyResult(
    /* [in] */ SharedProgressVectorEntry const & sharedProgressVectorEntry,
    /* [in] */ FullCopyReason::Enum fullCopyReason)
{
    ASSERT_IFNOT(
        fullCopyReason != FullCopyReason::Enum::Invalid, 
        "Invalid full copy reason in copy mode: {0}", fullCopyReason);

    return CopyModeResult(
        CopyModeFlag::Enum::Full,
        fullCopyReason,
        sharedProgressVectorEntry,
        Constants::InvalidLsn,
        Constants::InvalidLsn);
}

CopyModeResult CopyModeResult::CreatePartialCopyResult(
    /* [in] */ SharedProgressVectorEntry const & sharedProgressVectorEntry,
    /* [in] */ std::int64_t sourceStartingLsn,
    /* [in] */ std::int64_t targetStartingLsn)
{
    return CopyModeResult(
        CopyModeFlag::Enum::Partial,
        FullCopyReason::Enum::Invalid,
        sharedProgressVectorEntry,
        sourceStartingLsn,
        targetStartingLsn);
}

CopyModeResult CopyModeResult::CreateFalseProgressCopyResult(
    /* [in] */ std::int64_t lastRecoveredAtomicRedoOperationLsnAtTarget,
    /* [in] */ SharedProgressVectorEntry const & sharedProgressVectorEntry,
    /* [in] */ std::int64_t sourceStartingLsn,
    /* [in] */ std::int64_t targetStartingLsn)
{
    if (lastRecoveredAtomicRedoOperationLsnAtTarget > sourceStartingLsn)
    {
        return CreateFullCopyResult(
            sharedProgressVectorEntry,
            FullCopyReason::Enum::AtomicRedoOperationFalseProgressed);
    }

    return CopyModeResult(
        CopyModeFlag::Enum::FalseProgress | CopyModeFlag::Enum::Partial,
        FullCopyReason::Enum::Invalid,
        sharedProgressVectorEntry,
        sourceStartingLsn,
        targetStartingLsn);
}
