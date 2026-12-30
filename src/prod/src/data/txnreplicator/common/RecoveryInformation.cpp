// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "Common/AssertWF.h"
#include "RecoveryInformation.h"

import std;

using namespace TxnReplicator;

RecoveryInformation::RecoveryInformation()
    : KObject()
    , logCompleteCheckpointAfterRecovery_(false)
    , shouldRemoveLocalStateDueToIncompleteRestore_(false)
    , shouldSkipRecoveryDueToIncompleteChangeRoleNone_(false)
{
}

RecoveryInformation::RecoveryInformation(/* [in] */ bool shouldRemoveLocalStateDueToIncompleteRestore) noexcept
    : KObject()
    , logCompleteCheckpointAfterRecovery_(false)
    , shouldRemoveLocalStateDueToIncompleteRestore_(shouldRemoveLocalStateDueToIncompleteRestore)
    , shouldSkipRecoveryDueToIncompleteChangeRoleNone_(true)
{
}

RecoveryInformation::RecoveryInformation(
    /* [in] */ bool logCompleteCheckpointAfterRecovery,
    /* [in] */ bool shouldRemoveLocalStateDueToIncompleteRestore) noexcept
    : KObject()
    , logCompleteCheckpointAfterRecovery_(logCompleteCheckpointAfterRecovery)
    , shouldRemoveLocalStateDueToIncompleteRestore_(shouldRemoveLocalStateDueToIncompleteRestore)
    , shouldSkipRecoveryDueToIncompleteChangeRoleNone_(false)
{
    ASSERT_IFNOT(
        !shouldSkipRecoveryDueToIncompleteChangeRoleNone_,
        "RecoveryInformation is instantiated with shouldSkipRecoveryDueToIncompleteChangeRoleNone_ = true");
}

RecoveryInformation::RecoveryInformation(/* [in] */ RecoveryInformation const & other)
{
    if (this != &other)
    {
        logCompleteCheckpointAfterRecovery_ = other.logCompleteCheckpointAfterRecovery_;
        shouldRemoveLocalStateDueToIncompleteRestore_ = other.shouldRemoveLocalStateDueToIncompleteRestore_;
        shouldSkipRecoveryDueToIncompleteChangeRoleNone_ = other.shouldSkipRecoveryDueToIncompleteChangeRoleNone_;
    }
}

void RecoveryInformation::operator=(/* [in] */ RecoveryInformation const & other)
{
    if (this != &other)
    {
        logCompleteCheckpointAfterRecovery_ = other.logCompleteCheckpointAfterRecovery_;
        shouldRemoveLocalStateDueToIncompleteRestore_ = other.shouldRemoveLocalStateDueToIncompleteRestore_;
        shouldSkipRecoveryDueToIncompleteChangeRoleNone_ = other.shouldSkipRecoveryDueToIncompleteChangeRoleNone_;
    }
}
