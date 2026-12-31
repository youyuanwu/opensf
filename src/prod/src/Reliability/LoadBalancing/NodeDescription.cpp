// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "NodeTypes.h"
#include "ServiceModel/Constants.h"

import std;
import opensf.common.formatting;
import opensf.common.strings;
import opensf.loadbalancing.descriptions;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;

GlobalWString const NodeDescription::FormatHeader = make_global<std::wstring>(L"NodeId:NodeInstance (NodeProperties) FaultDomainId UpgradeDomainId State DeactivationIntent DeactivationStatus CapacityRatios Capacities");

NodeDescription::NodeDescription(
    Federation::NodeInstance nodeInstance, 
    bool isUp, 
    Reliability::NodeDeactivationIntent::Enum deactivationIntent,
    Reliability::NodeDeactivationStatus::Enum deactivationStatus,
    std::map<std::wstring, std::wstring> && nodeProperties,
    DomainId && faultDomainId,
    std::wstring && upgradeDomainId,
    std::map<std::wstring, unsigned int> && capacityRatios,
    std::map<std::wstring, unsigned int> && capacities)
    : nodeInstance_(nodeInstance), 
    isUp_(isUp), 
    deactivationIntent_(deactivationIntent),
    deactivationStatus_(deactivationStatus),
    nodeProperties_(std::move(nodeProperties)),
    faultDomainId_(std::move(faultDomainId)),
    upgradeDomainId_(std::move(upgradeDomainId)),
    capacityRatios_(std::move(capacityRatios)),
    capacities_(std::move(capacities)),
    nodeIndex_(UINT64_MAX)
{
    if (faultDomainId_.empty())
    {
        faultDomainId_.push_back(nodeInstance.Id.ToString() + L"_fd");
    }

    if (upgradeDomainId_.empty())
    {
        upgradeDomainId_ = nodeInstance.Id.ToString() + L"_ud";
    }
}

NodeDescription::NodeDescription(NodeDescription && other)
    : nodeInstance_(other.nodeInstance_), 
    isUp_(other.isUp_),
    deactivationIntent_(other.deactivationIntent_),
    deactivationStatus_(other.deactivationStatus_),
    nodeProperties_(std::move(other.nodeProperties_)),
    faultDomainId_(std::move(other.faultDomainId_)),
    upgradeDomainId_(std::move(other.upgradeDomainId_)),
    capacityRatios_(std::move(other.capacityRatios_)),
    capacities_(std::move(other.capacities_)),
    nodeIndex_(other.nodeIndex_)
{
}

NodeDescription::NodeDescription(NodeDescription const & other)
    : nodeInstance_(other.nodeInstance_), 
    isUp_(other.isUp_), 
    deactivationIntent_(other.deactivationIntent_),
    deactivationStatus_(other.deactivationStatus_),
    nodeProperties_(other.nodeProperties_),
    faultDomainId_(other.faultDomainId_),
    upgradeDomainId_(other.upgradeDomainId_),
    capacityRatios_(other.capacityRatios_),
    capacities_(other.capacities_),
    nodeIndex_(other.nodeIndex_)
{
}

NodeDescription & NodeDescription::operator = (NodeDescription && other)
{
    if (this != &other)
    {
        nodeInstance_ = other.nodeInstance_;
        isUp_ = other.isUp_;
        deactivationIntent_ = other.deactivationIntent_;
        deactivationStatus_ = other.deactivationStatus_;
        nodeProperties_ = std::move(other.nodeProperties_);
        faultDomainId_ = std::move(other.faultDomainId_);
        upgradeDomainId_ = std::move(other.upgradeDomainId_);
        capacityRatios_ = std::move(other.capacityRatios_);
        capacities_ = std::move(other.capacities_);
        nodeIndex_ = other.nodeIndex_;
    }

    return *this;
}

void NodeDescription::WriteTo(TextWriter& writer, FormatOptions const&) const
{
    writer.Write("{0} ({1}) {2} {3} {4} {5} {6} {7} {8} {9}",
        nodeInstance_,
        nodeProperties_,
        faultDomainId_,
        upgradeDomainId_,
        isUp_,
        deactivationIntent_,
        deactivationStatus_,
        capacityRatios_,
        capacities_,
        nodeIndex_);
}

void NodeDescription::WriteToEtw(std::uint16_t contextSequenceId) const
{
    WritePLBDump(contextSequenceId, wformatString(*this));
}

void Reliability::LoadBalancingComponent::NodeDescription::CorrectCpuCapacity()
{
    for (auto capacityIter = capacities_.begin(); capacityIter != capacities_.end(); ++capacityIter)
    {
        if (capacityIter->first == ServiceModel::Constants::SystemMetricNameCpuCores)
        {
            capacityIter->second = capacityIter->second * ServiceModel::Constants::ResourceGovernanceCpuCorrectionFactor;
        }
    }
}
