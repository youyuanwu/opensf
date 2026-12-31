// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/Global.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/ServicePackageIdentifier.h"
#include "ServicePackageDescription.h"

import std;
import opensf.common.formatting;
import opensf.common.strings;
import opensf.loadbalancing.descriptions;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;

GlobalWString const ServicePackageDescription::FormatHeader = make_global<std::wstring>(L"Service package descriptions");

ServicePackageDescription::ServicePackageDescription(
    ServiceModel::ServicePackageIdentifier  && servicePackageIdentifier,
    std::map<std::wstring, double> && requiredResources,
    std::vector<std::wstring> && containersImages)
    : servicePackageIdentifier_(std::move(servicePackageIdentifier)),
    requiredResources_(std::move(requiredResources)),
    containersImages_(std::move(containersImages))
{
    CorrectCpuMetric();
}

ServicePackageDescription::ServicePackageDescription(ServicePackageDescription const& other)
    : servicePackageIdentifier_(other.servicePackageIdentifier_),
    requiredResources_(other.requiredResources_),
    containersImages_(other.containersImages_)
{
    CorrectCpuMetric();
}

ServicePackageDescription::ServicePackageDescription(ServicePackageDescription && other)
    : servicePackageIdentifier_(std::move(other.servicePackageIdentifier_)),
    requiredResources_(std::move(other.requiredResources_)),
    containersImages_(std::move(other.containersImages_))
{
    CorrectCpuMetric();
}

Reliability::LoadBalancingComponent::ServicePackageDescription::ServicePackageDescription(
    ServicePackageDescription const & sp1,
    ServicePackageDescription const & sp2)
    : servicePackageIdentifier_(sp1.servicePackageIdentifier_),
    requiredResources_(sp1.requiredResources_),
    containersImages_(sp1.containersImages_)
{
    TESTASSERT_IFNOT(sp1.servicePackageIdentifier_ == sp2.servicePackageIdentifier_,
        "Illegal merge of two service packages {0} and {1}",
        sp1,
        sp2);
    // Used during upgrade: resulting SP will have maximum of resources.
    for (auto const& resource : sp2.requiredResources_)
    {
        auto sp1ResourceIt = requiredResources_.find(resource.first);
        if (sp1ResourceIt == requiredResources_.end())
        {
            requiredResources_.insert(std::make_pair(resource.first, resource.second));
        }
        else if (sp1ResourceIt->second < resource.second)
        {
            sp1ResourceIt->second = resource.second;
        }
    }

    for (auto const& imageName : sp2.containersImages_)
    {
        if (std::find(containersImages_.begin(), containersImages_.end(), imageName) == containersImages_.end())
        {
            containersImages_.push_back(imageName);
        }
    }

    CorrectCpuMetric();
}

ServicePackageDescription & ServicePackageDescription::operator = (ServicePackageDescription && other)
{
    if (this != &other)
    {
        servicePackageIdentifier_ = std::move(other.servicePackageIdentifier_);
        requiredResources_ = std::move(other.requiredResources_);
        containersImages_ = std::move(other.containersImages_);
        CorrectCpuMetric();
    }
    return *this;
}

bool ServicePackageDescription::operator == (ServicePackageDescription const& other) const
{
    return servicePackageIdentifier_ == other.servicePackageIdentifier_ &&
        requiredResources_ == other.requiredResources_ &&
        containersImages_ == other.containersImages_;
}

bool ServicePackageDescription::operator != (ServicePackageDescription const& other) const
{
    return !(*this == other);
}

unsigned int ServicePackageDescription::GetMetricRgReservation(std::wstring const & metricName) const
{
    auto itResource = correctedRequiredResources_.find(metricName);
    if (itResource != correctedRequiredResources_.end())
    {
        return itResource->second;
    }
    return 0;
}

bool ServicePackageDescription::IsAnyResourceReservationIncreased(ServicePackageDescription const & other)
{
    TESTASSERT_IF(servicePackageIdentifier_ != other.servicePackageIdentifier_, "It is not allowed to compare resources for two different service packages.");

    for (auto const& upgradingResource : other.requiredResources_)
    {
        auto currentResource = requiredResources_.find(upgradingResource.first);
        if (currentResource != requiredResources_.end())
        {
            if (upgradingResource.second > currentResource->second)
            {
                return true;
            }
        }
        //this resource was not used before the upgrade at all
        else
        {
            return true;
        }
    }

    return false;
}

void ServicePackageDescription::WriteTo(TextWriter& writer, FormatOptions const &) const
{
    writer.Write("{0} {1} {2}", servicePackageIdentifier_, requiredResources_, containersImages_);
}

void ServicePackageDescription::WriteToEtw(std::uint16_t contextSequenceId) const
{
    WritePLBDump(contextSequenceId, wformatString(*this));
}

void ServicePackageDescription::CorrectCpuMetric()
{
    correctedRequiredResources_.clear();
    for (auto reqResource : requiredResources_)
    {
        unsigned int value;
        if (reqResource.first == ServiceModel::Constants::SystemMetricNameCpuCores)
        {
            value = static_cast<unsigned int>(ceil(reqResource.second * ServiceModel::Constants::ResourceGovernanceCpuCorrectionFactor));
        }
        else
        {
            value = static_cast<unsigned int>(reqResource.second);
        }
        correctedRequiredResources_.insert(std::make_pair(reqResource.first, value));
    }
}