// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import opensf.fabrictypes;
#include "Common/Global.h"
#include "Common/Guid.h"
#include "Common/LargeInteger.h"
#include "Common/StringUtility.h"
#include "Constants.h"

import std;
import opensf.common.formatting;
import opensf.healthmanager.ids;

using namespace Common;
using namespace Management::HealthManager;

DeployedServicePackageHealthId::DeployedServicePackageHealthId()
    : applicationName_()
    , serviceManifestName_()
    , servicePackageActivationId_()
{
}

DeployedServicePackageHealthId::DeployedServicePackageHealthId(
    std::wstring const & applicationName,
    std::wstring const & serviceManifestName,
    std::wstring const & servicePackageActivationId,
    NodeHealthId const & nodeId)
    : applicationName_(applicationName)
    , serviceManifestName_(serviceManifestName)
    , servicePackageActivationId_(servicePackageActivationId)
    , nodeId_(nodeId)
{
}

DeployedServicePackageHealthId::DeployedServicePackageHealthId(
    std::wstring && applicationName,
    std::wstring && serviceManifestName,
    std::wstring && servicePackageActivationId,
    NodeHealthId const & nodeId)
    : applicationName_(std::move(applicationName))
    , serviceManifestName_(std::move(serviceManifestName))
    , servicePackageActivationId_(std::move(servicePackageActivationId))
    , nodeId_(nodeId)
{
}

DeployedServicePackageHealthId::DeployedServicePackageHealthId(DeployedServicePackageHealthId const & other)
    : applicationName_(other.applicationName_)
    , serviceManifestName_(other.serviceManifestName_)
    , servicePackageActivationId_(other.servicePackageActivationId_)
    , nodeId_(other.nodeId_)
{
}

DeployedServicePackageHealthId & DeployedServicePackageHealthId::operator = (DeployedServicePackageHealthId const & other)
{
    if (this != &other)
    {
        applicationName_ = other.applicationName_;
        serviceManifestName_ = other.serviceManifestName_;
        servicePackageActivationId_ = other.servicePackageActivationId_;
        nodeId_ = other.nodeId_;
    }

    return *this;
}

DeployedServicePackageHealthId::DeployedServicePackageHealthId(DeployedServicePackageHealthId && other)
    : applicationName_(std::move(other.applicationName_))
    , serviceManifestName_(std::move(other.serviceManifestName_))
    , servicePackageActivationId_(std::move(other.servicePackageActivationId_))
    , nodeId_(std::move(other.nodeId_))
{
}

DeployedServicePackageHealthId & DeployedServicePackageHealthId::operator = (DeployedServicePackageHealthId && other)
{
    if (this != &other)
    {
        applicationName_ = std::move(other.applicationName_);
        serviceManifestName_ = std::move(other.serviceManifestName_);
        servicePackageActivationId_ = std::move(other.servicePackageActivationId_);
        nodeId_ = std::move(other.nodeId_);
     }

    return *this;
}

DeployedServicePackageHealthId::~DeployedServicePackageHealthId()
{
}

bool DeployedServicePackageHealthId::operator == (DeployedServicePackageHealthId const & other) const
{
    return applicationName_ == other.applicationName_ &&
           nodeId_ == other.nodeId_ &&
           serviceManifestName_ == other.serviceManifestName_ &&
           servicePackageActivationId_ == other.servicePackageActivationId_;
}

bool DeployedServicePackageHealthId::operator != (DeployedServicePackageHealthId const & other) const
{
    return !(*this == other);
}

bool DeployedServicePackageHealthId::operator < (DeployedServicePackageHealthId const & other) const
{
    if (nodeId_ == other.nodeId_)
    {
        if (applicationName_ == other.applicationName_)
        {
            if (serviceManifestName_ == other.serviceManifestName_)
            {
                return servicePackageActivationId_ < other.servicePackageActivationId_;
            }

            return serviceManifestName_ < other.serviceManifestName_;             
        }
        
        return applicationName_ < other.applicationName_;
    }
    
    return nodeId_ < other.nodeId_;
}

void DeployedServicePackageHealthId::WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const
{
    if (servicePackageActivationId_.empty())
    {
        w.Write(
            "{0}{1}{2}{3}{4}",
            applicationName_,
            Constants::TokenDelimeter,
            serviceManifestName_,
            Constants::TokenDelimeter,
            nodeId_);
    }
    else
    {
        w.Write(
            "{0}{1}{2}{3}{4}{5}{6}",
            applicationName_,
            Constants::TokenDelimeter,
            serviceManifestName_,
            Constants::TokenDelimeter,
            servicePackageActivationId_,
            Constants::TokenDelimeter,
            nodeId_);
    }
}

std::wstring DeployedServicePackageHealthId::ToString() const
{
    return wformatString(*this);
}

// Test hooks
bool DeployedServicePackageHealthId::TryParse(
    std::wstring const & entityIdStr,
    /* [in][out] */ std::wstring & applicationName,
    /* [in][out] */ std::wstring & serviceManifestName,
    /* [in][out] */ std::wstring & servicePackageActivationId,
    /* [in][out] */ NodeHealthId & nodeId)
{
    std::vector<std::wstring> tokens;
    StringUtility::Split<std::wstring>(entityIdStr, tokens, Constants::TokenDelimeter, false); // servicePackageActivationId can be empty.
    if (tokens.size() != 4)
    {
        return false;
    }
    
    if (!LargeInteger::TryParse(tokens[3], nodeId))
    {
        return false;
    }

    applicationName = tokens[0];
    serviceManifestName = tokens[1];
    servicePackageActivationId = tokens[2];

    return true;
}
