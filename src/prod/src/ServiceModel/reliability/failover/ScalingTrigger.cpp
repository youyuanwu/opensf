// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/SizeEstimationMacros.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.serialization;
import opensf.fabrictypes.internal;
import opensf.servicemodel.failover;

using namespace std;
using namespace Common;
using namespace Reliability;

INITIALIZE_SIZE_ESTIMATION(ScalingTrigger)

ScalingTrigger::ScalingTrigger()
    : kind_(ScalingTriggerKind::Invalid)
{

}

ScalingTrigger::ScalingTrigger(ScalingTriggerKind::Enum kind)
    : kind_(kind)
{
}

bool ScalingTrigger::Equals(ScalingTriggerSPtr const & other, bool ignoreDynamicContent) const
{
    static_cast<void>(ignoreDynamicContent);
    if (other == nullptr)
    {
        return false;
    }
    return kind_ == other->kind_;
}

void ScalingTrigger::WriteTo(TextWriter & w, FormatOptions const&) const
{
    w.Write("{0}", kind_);
}

Common::SfStatus ScalingTrigger::GetTypeInformation(
    /* [out] */ Serialization::FabricTypeInformation & typeInformation) const
{
    typeInformation.buffer = reinterpret_cast<std::uint8_t const *>(&kind_);
    typeInformation.length = sizeof(kind_);
    return FabricSerializationStatus::Success;
}

Common::SfResult Reliability::ScalingTrigger::CheckScalingTrigger(std::shared_ptr<ScalingTrigger>* scalingTriggerSPtr)
{
    //if the scaling policy is None that means the user is calling update service and resetting it so no need to keep it
    if (*scalingTriggerSPtr != nullptr && (*scalingTriggerSPtr)->Kind == ScalingTriggerKind::Invalid)
    {
        scalingTriggerSPtr->reset();
        *scalingTriggerSPtr = nullptr;
    }
    return Common::HResultValues::Success;
}

Serialization::IFabricSerializable * ScalingTrigger::FabricSerializerActivator(
    Serialization::FabricTypeInformation typeInformation)
{
    if (typeInformation.buffer == nullptr ||
        typeInformation.length != sizeof(ScalingTriggerKind::Enum))
    {
        return nullptr;
    }

    ScalingTriggerKind::Enum kind = *(reinterpret_cast<ScalingTriggerKind::Enum const *>(typeInformation.buffer));

    switch (kind)
    {
    case ScalingTriggerKind::AveragePartitionLoad:
        return new AveragePartitionLoadScalingTrigger();
    case ScalingTriggerKind::AverageServiceLoad:
        return new AverageServiceLoadScalingTrigger();
    default:
        return nullptr;
    }
}

 ScalingTriggerSPtr ScalingTrigger::CreateSPtr(ScalingTriggerKind::Enum kind)
{
    switch (kind)
    {
    case ScalingTriggerKind::AveragePartitionLoad:
        return make_shared<AveragePartitionLoadScalingTrigger>();
    case ScalingTriggerKind::AverageServiceLoad:
        return make_shared<AverageServiceLoadScalingTrigger>();
    default:
        return nullptr;
    }
}

Common::ErrorCode ScalingTrigger::FromPublicApi(FABRIC_SCALING_TRIGGER const & policy)
{
    static_cast<void>(policy);
    kind_ = ScalingTriggerKind::Invalid;
    return ErrorCodeValue::Success;
}

void ScalingTrigger::ToPublicApi(Common::ScopedHeap & heap, FABRIC_SCALING_TRIGGER & scalingTrigger) const
{
    static_cast<void>(heap);
    scalingTrigger.ScalingTriggerKind = FABRIC_SCALING_TRIGGER_KIND_INVALID;
    scalingTrigger.ScalingTriggerDescription = nullptr;
}

Common::ErrorCode ScalingTrigger::Validate(bool isStateful) const
{
    static_cast<void>(isStateful);
    return ErrorCodeValue::InvalidServiceScalingPolicy;
}

