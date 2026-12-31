//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

import std;
import opensf.common.formatting;
import opensf.servicemodel.upgrades;

using namespace Common;
using namespace ServiceModel;

NamingUri ContainerGroupDeploymentUtility::GetApplicationName(std::wstring const &deploymentName)
{
    return NamingUri(deploymentName);
}

NamingUri ContainerGroupDeploymentUtility::GetServiceName(std::wstring const &deploymentName, std::wstring const &instanceName)
{
    return NamingUri(wformatString("{0}{1}{2}", deploymentName, NamingUri::SegmentDelimiter, instanceName));
}

std::wstring ContainerGroupDeploymentUtility::GetServiceManifestName(std::wstring const &deploymentName)
{
    return wformatString("{0}Pkg", deploymentName);
}

std::wstring ContainerGroupDeploymentUtility::GetCodePackageName(std::wstring const &containerName)
{
    return wformatString("{0}Pkg", containerName);
}
