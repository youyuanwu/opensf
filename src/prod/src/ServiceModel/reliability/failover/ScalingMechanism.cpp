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

INITIALIZE_SIZE_ESTIMATION(ScalingMechanism)

ScalingMechanism::ScalingMechanism()
    : kind_(ScalingMechanismKind::Invalid)
{

}

ScalingMechanism::ScalingMechanism(ScalingMechanismKind::Enum kind)
    : kind_(kind)
{
}

bool ScalingMechanism::Equals(ScalingMechanismSPtr const & other, bool ignoreDynamicContent) const
{
    static_cast<void>(ignoreDynamicContent);
    if (other == nullptr)
    {
        return false;
    }
    return kind_ == other->kind_;
}

void ScalingMechanism::WriteTo(TextWriter & w, FormatOptions const&) const
{
    w.Write("{0}", kind_);
}

Common::SfStatus ScalingMechanism::GetTypeInformation(
    /* [out] */ Serialization::FabricTypeInformation & typeInformation) const
{
    typeInformation.buffer = reinterpret_cast<std::uint8_t const *>(&kind_);
    typeInformation.length = sizeof(kind_);
    return FabricSerializationStatus::Success;
}

Serialization::IFabricSerializable * ScalingMechanism::FabricSerializerActivator(
    Serialization::FabricTypeInformation typeInformation)
{
    if (typeInformation.buffer == nullptr ||
        typeInformation.length != sizeof(ScalingMechanismKind::Enum))
    {
        return nullptr;
    }

    ScalingMechanismKind::Enum kind = *(reinterpret_cast<ScalingMechanismKind::Enum const *>(typeInformation.buffer));

    switch (kind)
    {
    case ScalingMechanismKind::AddRemoveIncrementalNamedPartition:
        return new AddRemoveIncrementalNamedPartitionScalingMechanism();
    case ScalingMechanismKind::PartitionInstanceCount:
        return new InstanceCountScalingMechanism();
    default:
        return nullptr;
    }
}

Common::SfResult ScalingMechanism::CheckScalingMechanism(std::shared_ptr<ScalingMechanism> * scalingMechanismSptr)
{
    //if the scaling policy is None that means the user is calling update service and resetting it so no need to keep it
    if (*scalingMechanismSptr != nullptr && (*scalingMechanismSptr)->Kind == ScalingMechanismKind::Invalid)
    {
        scalingMechanismSptr->reset();
        *scalingMechanismSptr = nullptr;
    }
    return Common::HResultValues::Success;
}

ScalingMechanismSPtr ScalingMechanism::CreateSPtr(ScalingMechanismKind::Enum kind)
{
    switch (kind)
    {
    case ScalingMechanismKind::AddRemoveIncrementalNamedPartition:
        return make_shared<AddRemoveIncrementalNamedPartitionScalingMechanism>();
    case ScalingMechanismKind::PartitionInstanceCount:
        return make_shared<InstanceCountScalingMechanism>();
    default:
        return nullptr;
    }
}

Common::ErrorCode ScalingMechanism::FromPublicApi(FABRIC_SCALING_MECHANISM const & mechanism)
{
    static_cast<void>(mechanism);
    kind_ = ScalingMechanismKind::Invalid;
    return ErrorCodeValue::Success;
}

void ScalingMechanism::ToPublicApi(Common::ScopedHeap & heap, FABRIC_SCALING_MECHANISM & scalingMechanism) const
{
    static_cast<void>(heap);
    scalingMechanism.ScalingMechanismKind = FABRIC_SCALING_MECHANISM_INVALID;
    scalingMechanism.ScalingMechanismDescription = nullptr;
}

Common::ErrorCode ScalingMechanism::Validate(bool isStateful) const
{
    static_cast<void>(isStateful);
    return ErrorCodeValue::InvalidServiceScalingPolicy;
}
