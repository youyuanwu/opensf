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

DeployedApplicationHealthId::DeployedApplicationHealthId()
    : applicationName_()
    , nodeId_()
{
}

DeployedApplicationHealthId::DeployedApplicationHealthId(
    std::wstring const & applicationName,
    NodeHealthId const & nodeId)
    : applicationName_(applicationName)
    , nodeId_(nodeId)
{
}

DeployedApplicationHealthId::DeployedApplicationHealthId(
    std::wstring && applicationName,
    NodeHealthId const & nodeId)
    : applicationName_(std::move(applicationName))
    , nodeId_(nodeId)
{
}

DeployedApplicationHealthId::DeployedApplicationHealthId(DeployedApplicationHealthId const & other)
    : applicationName_(other.applicationName_)
    , nodeId_(other.nodeId_)
{
}

DeployedApplicationHealthId & DeployedApplicationHealthId::operator = (DeployedApplicationHealthId const & other)
{
    if (this != &other)
    {
        applicationName_ = other.applicationName_;
        nodeId_ = other.nodeId_;
    }

    return *this;
}

DeployedApplicationHealthId::DeployedApplicationHealthId(DeployedApplicationHealthId && other)
    : applicationName_(std::move(other.applicationName_))
    , nodeId_(std::move(other.nodeId_))
{
}

DeployedApplicationHealthId & DeployedApplicationHealthId::operator = (DeployedApplicationHealthId && other)
{
    if (this != &other)
    {
        applicationName_ = std::move(other.applicationName_);
        nodeId_ = std::move(other.nodeId_);
     }

    return *this;
}

DeployedApplicationHealthId::~DeployedApplicationHealthId()
{
}

bool DeployedApplicationHealthId::operator == (DeployedApplicationHealthId const & other) const
{
    return applicationName_ == other.applicationName_ &&
           nodeId_ == other.nodeId_;
}

bool DeployedApplicationHealthId::operator != (DeployedApplicationHealthId const & other) const
{
    return !(*this == other);
}

bool DeployedApplicationHealthId::operator < (DeployedApplicationHealthId const & other) const
{
    if (applicationName_ == other.applicationName_)
    {
        return nodeId_ < other.nodeId_;
    }
    else
    {
        return applicationName_ < other.applicationName_;
    }
}

void DeployedApplicationHealthId::WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.Write(
        "{0}{1}{2}",
        applicationName_,
        Constants::TokenDelimeter,
        nodeId_);
}

std::wstring DeployedApplicationHealthId::ToString() const
{
    return wformatString(*this);
}

// Test hooks
bool DeployedApplicationHealthId::TryParse(
    std::wstring const & entityIdStr,
    /* [in][out] */ std::wstring & applicationName,
    /* [in][out] */ NodeHealthId & nodeId)
{
    std::vector<std::wstring> tokens;
    StringUtility::Split<std::wstring>(entityIdStr, tokens, Constants::TokenDelimeter);
    if (tokens.size() != 2)
    {
        return false;
    }
    
    if (!LargeInteger::TryParse(tokens[1], nodeId))
    {
        return false;
    }

    applicationName = tokens[0];
    return true;
}
