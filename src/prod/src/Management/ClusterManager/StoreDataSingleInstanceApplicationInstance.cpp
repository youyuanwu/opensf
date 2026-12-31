//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

import std;
import opensf.common.tracing;
import opensf.clustermanager.rollout;

using namespace Common;
using namespace ServiceModel;
using namespace Management::ClusterManager;

StoreDataSingleInstanceApplicationInstance::StoreDataSingleInstanceApplicationInstance(
    std::wstring const & deploymentName,
    ServiceModelVersion const & version)
    : DeploymentName(deploymentName)
    , TypeVersion(version)
    , ApplicationDescription()
{
}

StoreDataSingleInstanceApplicationInstance::StoreDataSingleInstanceApplicationInstance(
    std::wstring const & deploymentName,
    ServiceModelVersion const & version,
    ModelV2::ApplicationDescription const & description)
    : DeploymentName(deploymentName)
    , TypeVersion(version)
    , ApplicationDescription(description)
{
}

std::wstring const & StoreDataSingleInstanceApplicationInstance::get_Type() const
{
    return Constants::StoreType_SingleInstanceApplicationInstance;
}

void StoreDataSingleInstanceApplicationInstance::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write(
        "StoreDataSingleInstanceApplicationInstance({0}:{1}, Description: {2})",
        DeploymentName,
        TypeVersion,
        ApplicationDescription);
}

std::wstring StoreDataSingleInstanceApplicationInstance::ConstructKey() const
{
    std::wstring temp;
    StringWriter writer(temp);
    writer.Write("{0}{1}{2}",
        DeploymentName,
        Constants::TokenDelimeter,
        TypeVersion);
    return temp;
}

std::wstring StoreDataSingleInstanceApplicationInstance::GetDeploymentNameKeyPrefix() const
{
    std::wstring temp;
    StringWriter writer(temp);
    writer.Write("{0}{1}",
        DeploymentName,
        Constants::TokenDelimeter);
    return temp;
}
