// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.hosting.registration;
import opensf.servicemodel.hosting;

using namespace ServiceModel;
using namespace Hosting2;

ServicePackageInstanceContext::ServicePackageInstanceContext()
    : servicePackageInstanceId_(),    
    applicationEnvironment_()
{
}

ServicePackageInstanceContext::ServicePackageInstanceContext(
    std::wstring const & servicePackageName,
    ServicePackageActivationContext activationContext,
	std::wstring const & servicePackagePublicActivationId,
    std::wstring const & applicationName,
    ApplicationIdentifier const & applicationId,    
    ApplicationEnvironmentContextSPtr const & applicationEnvironment)
    : servicePackageInstanceId_(ServicePackageIdentifier(applicationId, servicePackageName), activationContext, servicePackagePublicActivationId),
    applicationEnvironment_(applicationEnvironment),
    applicationName_(applicationName)
{
}

ServicePackageInstanceContext::ServicePackageInstanceContext(ServicePackageInstanceContext const & other)
    : servicePackageInstanceId_(other.servicePackageInstanceId_),    
    applicationEnvironment_(other.applicationEnvironment_),
    applicationName_(other.applicationName_)
{
}

ServicePackageInstanceContext::ServicePackageInstanceContext(ServicePackageInstanceContext && other)
    : servicePackageInstanceId_(std::move(other.servicePackageInstanceId_)),
    applicationEnvironment_(std::move(other.applicationEnvironment_)),
    applicationName_(std::move(other.applicationName_))
{
}

ServicePackageInstanceContext const & ServicePackageInstanceContext::operator = (ServicePackageInstanceContext const & other)
{
    if (this != &other)
    {
        this->servicePackageInstanceId_ = other.servicePackageInstanceId_;        
        this->applicationEnvironment_ = other.applicationEnvironment_;
        this->applicationName_ = other.applicationName_;
    }

    return *this;
}

ServicePackageInstanceContext const & ServicePackageInstanceContext::operator = (ServicePackageInstanceContext && other)
{
    if (this != &other)
    {
        this->servicePackageInstanceId_ = std::move(other.servicePackageInstanceId_);
        this->applicationEnvironment_ = std::move(other.applicationEnvironment_);
        this->applicationName_ = std::move(other.applicationName_);
    }

    return *this;
}
