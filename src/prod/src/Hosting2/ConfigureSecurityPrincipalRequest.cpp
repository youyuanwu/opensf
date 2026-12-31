// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.hosting.activation;
import opensf.common.formatting;

using namespace Common;
using namespace ServiceModel;

using namespace Hosting2;

ConfigureSecurityPrincipalRequest::ConfigureSecurityPrincipalRequest()
    : nodeId_(),
    applicationId_(),
    applicationPackageCounter_(),
    principalsDescription_(),
    allowedUserCreationFailureCount_(0),
    configureForNode_(false),
    updateExisting_(false)
{
}

ConfigureSecurityPrincipalRequest::ConfigureSecurityPrincipalRequest(
    std::wstring const & nodeId,
    std::wstring const & applicationId,
    std::uint32_t applicationPackageCounter,
    PrincipalsDescription const & principalsDescription,
    int const allowedUserCreationFailureCount,
    bool const configureForNode,
    bool const updateExisting)
    : nodeId_(nodeId),
    applicationId_(applicationId),
    applicationPackageCounter_(applicationPackageCounter),
    principalsDescription_(principalsDescription),
    allowedUserCreationFailureCount_(allowedUserCreationFailureCount),
    configureForNode_(configureForNode),
    updateExisting_(updateExisting)
{
}

ConfigureSecurityPrincipalRequest::ConfigureSecurityPrincipalRequest(ConfigureSecurityPrincipalRequest && other)
    : nodeId_(std::move(other.nodeId_)),
    applicationId_(std::move(other.applicationId_)),
    applicationPackageCounter_(std::move(other.applicationPackageCounter_)),
    principalsDescription_(std::move(other.principalsDescription_)),
    allowedUserCreationFailureCount_(std::move(other.allowedUserCreationFailureCount_)),
    configureForNode_(std::move(other.configureForNode_)),
    updateExisting_(std::move(other.updateExisting_))
{
}


ConfigureSecurityPrincipalRequest & ConfigureSecurityPrincipalRequest::operator=(ConfigureSecurityPrincipalRequest && other)
{
    if (this != &other)
    {
        nodeId_ = std::move(other.nodeId_);
        applicationId_ = std::move(other.applicationId_);
        applicationPackageCounter_ = std::move(other.applicationPackageCounter_);
        principalsDescription_ = std::move(other.principalsDescription_);
        allowedUserCreationFailureCount_ = std::move(other.allowedUserCreationFailureCount_);
        configureForNode_ = std::move(other.configureForNode_);
        updateExisting_ = std::move(other.updateExisting_);
    }

    return *this;
}

bool ConfigureSecurityPrincipalRequest::HasEmptyGroupsAndUsers() const
{
    return principalsDescription_.Groups.empty() && principalsDescription_.Users.empty();
}

void ConfigureSecurityPrincipalRequest::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("ConfigureSecurityPrincipalRequest { ");
    w.Write("NodeId = {0}", nodeId_);
    w.Write("ApplicationId = {0}", applicationId_);
    w.Write("ApplicationPackageCounter = {0}", applicationPackageCounter_);
    w.Write("PrincipalDescription = {0}", principalsDescription_);
    w.Write("AllowedUserCreationFailureCount = {0}", allowedUserCreationFailureCount_);
    w.Write("ConfigureForNode = {0}", configureForNode_);
    w.Write("UpdateExisting = {0}", updateExisting_);
    w.Write("}");
}
