// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RolloutContextType.h"

import std;
import opensf.common.tracing;
import opensf.clustermanager.rollout;

using namespace Common;
using namespace Naming;
using namespace ServiceModel;
using namespace Store;
using namespace Management::ClusterManager;

StringLiteral const TraceComponent("ApplicationUpdateContext");

RolloutContextType::Enum const ApplicationUpdateContextType(RolloutContextType::ApplicationUpdate);

ApplicationUpdateContext::ApplicationUpdateContext(
    Common::ComponentRoot const & replica,
    ClientRequestSPtr const & clientRequest,
    Common::NamingUri const & applicationName,
    ServiceModelApplicationId const & applicationId,
    Reliability::ApplicationCapacityDescription const & currentCapacity,
    Reliability::ApplicationCapacityDescription const & updatedCapacity)
    : RolloutContext(ApplicationUpdateContextType, replica, clientRequest)
    , applicationName_(applicationName)
    , applicationId_(applicationId)
    , currentCapacities_(currentCapacity)
    , updatedCapacities_(updatedCapacity)
{
}


ApplicationUpdateContext::ApplicationUpdateContext(ApplicationUpdateContext && other)
    : RolloutContext(std::move(other))
    , applicationName_(std::move(other.applicationName_))
    , applicationId_(std::move(other.applicationId_))
    , currentCapacities_(std::move(other.currentCapacities_))
    , updatedCapacities_(std::move(other.updatedCapacities_))
{
}

ApplicationUpdateContext::ApplicationUpdateContext(
    Common::NamingUri const & appName)
    : RolloutContext(ApplicationUpdateContextType)
    , applicationName_(appName)
    , applicationId_()
    , currentCapacities_()
    , updatedCapacities_()
{
}

ApplicationUpdateContext & ApplicationUpdateContext::operator=(
    ApplicationUpdateContext && other)
{
    if (this != &other)
    {
        __super::operator = (std::move(other));
        this->applicationName_ = std::move(other.applicationName_);
        this->applicationId_ = std::move(other.applicationId_);
        this->currentCapacities_ = std::move(other.currentCapacities_);
        this->updatedCapacities_ = std::move(other.updatedCapacities_);
    }

    return *this;
}

std::wstring const & ApplicationUpdateContext::get_Type() const
{
    return Constants::StoreType_ApplicationUpdateContext;
}

std::wstring ApplicationUpdateContext::ConstructKey() const
{
    std::wstring temp;
    StringWriter writer(temp);
    writer.Write("{0}", applicationName_);
    return temp;
}

void ApplicationUpdateContext::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.Write(
        "ApplicationUpdateContext({0})[name={1}, applicationId={2}, currentCapacities=[{3}], updatedCapacities=[{4}]]",
        this->Status, 
        applicationName_,
        applicationId_,
        currentCapacities_,
        updatedCapacities_);
}
