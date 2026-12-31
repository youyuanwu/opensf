// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RepairTaskTypes.h"
#include "UpdateRepairTaskHealthPolicyMessageBody.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;
using namespace Management::RepairManager;

UpdateRepairTaskHealthPolicyMessageBody::UpdateRepairTaskHealthPolicyMessageBody()
    : taskId_()
    , version_(0)
    , scope_()
    , performPreparingHealthCheckSPtr_()
    , performRestoringHealthCheckSPtr_()
{
}

UpdateRepairTaskHealthPolicyMessageBody::UpdateRepairTaskHealthPolicyMessageBody(
    RepairScopeIdentifierBaseSPtr const & scope,
    std::wstring const & taskId,
    std::int64_t version,
    std::shared_ptr<bool> const & performPreparingHealthCheckSPtr,
    std::shared_ptr<bool> const & performRestoringHealthCheckSPtr)
    : taskId_(taskId)
    , version_(version)
    , scope_(scope)
    , performPreparingHealthCheckSPtr_(std::move(performPreparingHealthCheckSPtr))
    , performRestoringHealthCheckSPtr_(std::move(performRestoringHealthCheckSPtr))
{
}

void UpdateRepairTaskHealthPolicyMessageBody::ReplaceScope(RepairScopeIdentifierBaseSPtr const & newScope)
{
    scope_ = newScope;
}

ErrorCode UpdateRepairTaskHealthPolicyMessageBody::FromPublicApi(FABRIC_REPAIR_TASK_HEALTH_POLICY_UPDATE_DESCRIPTION const & publicDescription)
{
    if (publicDescription.Scope == NULL) { return ErrorCodeValue::InvalidArgument; }
    auto error = RepairScopeIdentifierBase::CreateSPtrFromPublicApi(*publicDescription.Scope, scope_);
    if (!error.IsSuccess()) { return error; }

    auto hr = StringUtility::LpcwstrToWstring(
        publicDescription.RepairTaskId,
        false,
        taskId_);
    if (hr < 0) { return ErrorCode::FromHResult(hr); }

    version_ = static_cast<std::uint64_t>(publicDescription.Version);

    if (publicDescription.Flags & FABRIC_REPAIR_TASK_HEALTH_POLICY_UPDATE_SETTINGS_FLAGS::FABRIC_REPAIR_TASK_HEALTH_POLICY_UPDATE_SETTINGS_HONOR_PERFORM_PREPARING_HEALTH_CHECK)
    {
        performPreparingHealthCheckSPtr_ = std::make_shared<bool>(publicDescription.PerformPreparingHealthCheck == 1);
    }
    if (publicDescription.Flags & FABRIC_REPAIR_TASK_HEALTH_POLICY_UPDATE_SETTINGS_FLAGS::FABRIC_REPAIR_TASK_HEALTH_POLICY_UPDATE_SETTINGS_HONOR_PERFORM_RESTORING_HEALTH_CHECK)
    {
        performRestoringHealthCheckSPtr_ = std::make_shared<bool>(publicDescription.PerformRestoringHealthCheck == 1);
    }

    return ErrorCode::Success();
}

