//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include "Common/FormatHandler.h"

import std;
import opensf.common.tracing;
import opensf.servicemodel.manifest;

using namespace Common;
using namespace ServiceModel;

DeleteSingleInstanceDeploymentDescription::DeleteSingleInstanceDeploymentDescription(std::wstring const & deploymentName)
    : deploymentName_(deploymentName)
{
}

DeleteSingleInstanceDeploymentDescription DeleteSingleInstanceDeploymentDescription::operator=(
    DeleteSingleInstanceDeploymentDescription const & other)
{
    if (this != &other)
    {
        deploymentName_ = other.DeploymentName;
    }

    return *this;
}

std::string DeleteSingleInstanceDeploymentDescription::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "(deploymentName={0}";
    std::size_t index = 0;

    traceEvent.AddEventField<std::wstring>(format, name + ".deploymentName", index);
    return format;
}

void DeleteSingleInstanceDeploymentDescription::FillEventData(TraceEventContext & context) const
{
    context.Write<std::wstring>(deploymentName_);
}

void DeleteSingleInstanceDeploymentDescription::WriteTo(/* [in] */ Common::TextWriter & writer, Common::FormatOptions const &) const
{
    writer.Write("DeleteSingleInstanceDeploymentDescription({0})", deploymentName_);
}
