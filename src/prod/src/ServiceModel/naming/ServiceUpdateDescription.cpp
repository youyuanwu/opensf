// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/ServicePlacementPolicyHelper.h"
#include "Common/StringLiteral.h"
#include "Common/StringResource.h"
#include "ServiceModel/ServiceModelMacros.h"
#include "inc/resourceids.h"

import std;
import opensf.common.error;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.events;
import opensf.servicemodel.naming;

using namespace Common;
using namespace ServiceModel;
using namespace Reliability;
using namespace Naming;

StringLiteral const TraceComponent("KeyValueStoreReplica");    

ServiceUpdateDescription::ServiceUpdateDescription()
    : updateFlags_(Flags::None)
    , serviceKind_(FABRIC_SERVICE_KIND::FABRIC_SERVICE_KIND_INVALID)
    , targetReplicaSetSize_(0)
    , minReplicaSetSize_(0)
    , replicaRestartWaitDuration_(TimeSpan::MinValue)
    , quorumLossWaitDuration_(TimeSpan::MinValue)
    , standByReplicaKeepDuration_(TimeSpan::MinValue)
    , serviceCorrelations_()
    , placementConstraints_()
    , metrics_()
    , placementPolicies_()
    , defaultMoveCost_(FABRIC_MOVE_COST_LOW)
    , repartitionDescription_()
    , scalingPolicies_()
    , initializationData_()
{
}

ServiceUpdateDescription::ServiceUpdateDescription(
    bool isStateful,
    std::vector<std::wstring> && namesToAdd,
    std::vector<std::wstring> && namesToRemove)
    : ServiceUpdateDescription()
{
    // Initialize all to default, and only set repartition information
    if (isStateful)
    {
        serviceKind_ = FABRIC_SERVICE_KIND::FABRIC_SERVICE_KIND_STATEFUL;
    }
    else
    {
        serviceKind_ = FABRIC_SERVICE_KIND::FABRIC_SERVICE_KIND_STATELESS;
    }
    repartitionDescription_ = std::make_shared<Naming::NamedRepartitionDescription>(std::move(namesToAdd), std::move(namesToRemove));
}

ErrorCode ServiceUpdateDescription::FromPublicApi(FABRIC_SERVICE_UPDATE_DESCRIPTION const & updateDescription)
{
    switch (updateDescription.Kind)
    {
    case FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS:
    {
        if (updateDescription.Value == nullptr) { return ErrorCodeValue::ArgumentNull; }

        auto * stateless = reinterpret_cast<FABRIC_STATELESS_SERVICE_UPDATE_DESCRIPTION*>(updateDescription.Value);

        auto flags = stateless->Flags;

        auto validFlags = FABRIC_STATELESS_SERVICE_INSTANCE_COUNT |
            FABRIC_STATELESS_SERVICE_PLACEMENT_CONSTRAINTS |
            FABRIC_STATELESS_SERVICE_POLICY_LIST |
            FABRIC_STATELESS_SERVICE_CORRELATIONS |
            FABRIC_STATELESS_SERVICE_METRICS |
            FABRIC_STATELESS_SERVICE_MOVE_COST |
            FABRIC_STATELESS_SERVICE_SCALING_POLICY;

        if ((flags & ~validFlags) != 0) 
        { 
            return TraceAndGetInvalidArgumentError(wformatString(GET_NS_RC( Invalid_Flags ), flags));
        }
        
        serviceKind_ = FABRIC_SERVICE_KIND::FABRIC_SERVICE_KIND_STATELESS;

        if ((flags & FABRIC_STATELESS_SERVICE_INSTANCE_COUNT) != 0)
        {
            updateFlags_ |= Flags::TargetReplicaSetSize;
            targetReplicaSetSize_ = stateless->InstanceCount;
        }

        if (stateless->Reserved == nullptr) { break; }

        auto * statelessEx1 = reinterpret_cast<FABRIC_STATELESS_SERVICE_UPDATE_DESCRIPTION_EX1*>(stateless->Reserved);

        if ((flags & FABRIC_STATELESS_SERVICE_PLACEMENT_CONSTRAINTS) != 0)
        {
            updateFlags_ |= Flags::PlacementConstraints;
            auto hr = StringUtility::LpcwstrToWstring(statelessEx1->PlacementConstraints, true /*acceptNull*/, placementConstraints_);
            if (hr < 0) { return ErrorCode::FromHResult(hr); }
        }
  
        if ((flags & FABRIC_STATELESS_SERVICE_CORRELATIONS) != 0)
        {
            updateFlags_ |= Flags::Correlations;
            for (std::uint32_t i = 0; i < statelessEx1->CorrelationCount; i++)
            {
                std::wstring correlationServiceName;
                auto hr = StringUtility::LpcwstrToWstring(statelessEx1->Correlations[i].ServiceName, true /*acceptNull*/, correlationServiceName);
                if (hr < 0) { return ErrorCode::FromHResult(hr); }

                Reliability::ServiceCorrelationDescription correlationDescription(correlationServiceName, statelessEx1->Correlations[i].Scheme);

                serviceCorrelations_.push_back(correlationDescription);
            }
        }

        if ((flags & FABRIC_STATELESS_SERVICE_METRICS) != 0)
        {
            updateFlags_ |= Flags::Metrics;
            for (std::uint32_t i = 0; i < statelessEx1->MetricCount; i++)
            {
                std::wstring metricsName;
                auto hr = StringUtility::LpcwstrToWstring(statelessEx1->Metrics[i].Name, true /*acceptNull*/, metricsName);
                if (hr < 0) { return ErrorCode::FromHResult(hr); }
                metrics_.push_back(Reliability::ServiceLoadMetricDescription(
                    std::move(metricsName),
                    statelessEx1->Metrics[i].Weight,
                    statelessEx1->Metrics[i].PrimaryDefaultLoad,
                    statelessEx1->Metrics[i].SecondaryDefaultLoad));
            }
        }

        if ((flags & FABRIC_STATELESS_SERVICE_POLICY_LIST) != 0)
        {
            updateFlags_ |= Flags::PlacementPolicyList;
            auto pList = reinterpret_cast<FABRIC_SERVICE_PLACEMENT_POLICY_LIST*>(statelessEx1->PolicyList);

            for (std::uint32_t i = 0; i < pList->PolicyCount; i++)
            {
                std::wstring domainName;
                FABRIC_SERVICE_PLACEMENT_POLICY_DESCRIPTION & policyDesc = pList->Policies[i];
                ServicePlacementPolicyHelper::PolicyDescriptionToDomainName(policyDesc, domainName);
                placementPolicies_.push_back(ServiceModel::ServicePlacementPolicyDescription(std::move(domainName), policyDesc.Type));
            }
        }

        if (statelessEx1->Reserved == nullptr) { break; }

        auto * statelessEx2 = reinterpret_cast<FABRIC_STATELESS_SERVICE_UPDATE_DESCRIPTION_EX2*>(statelessEx1->Reserved);

        if ((flags & FABRIC_STATELESS_SERVICE_MOVE_COST) != 0)
        {
            updateFlags_ |= Flags::DefaultMoveCost;
            defaultMoveCost_ = statelessEx2->DefaultMoveCost;
        }

        if (statelessEx2->Reserved == nullptr) { break; }

        auto * statelessEx3 = reinterpret_cast<FABRIC_STATELESS_SERVICE_UPDATE_DESCRIPTION_EX3*>(statelessEx2->Reserved);

        auto error = this->FromRepartitionDescription(statelessEx3->RepartitionKind, statelessEx3->RepartitionDescription);
        if (!error.IsSuccess()) { return error; }

        if ((flags & FABRIC_STATELESS_SERVICE_SCALING_POLICY) != 0)
        {
            updateFlags_ |= Flags::ScalingPolicy;

            if (statelessEx3->ScalingPolicyCount > 1)
            {
                // Currently, only one scaling policy is allowed per service.
                // Vector is there for future uses (when services could have multiple scaling policies).
                return ErrorCode(ErrorCodeValue::InvalidServiceScalingPolicy, wformatString(GET_NS_RC(ScalingPolicy_Scaling_Count), statelessEx3->ScalingPolicyCount));
            }
            if (statelessEx3->ScalingPolicyCount > 0)
            {
                for (std::uint32_t i = 0; i < statelessEx3->ScalingPolicyCount; i++)
                {
                    Reliability::ServiceScalingPolicyDescription scalingDescription;
                    auto scalingError = scalingDescription.FromPublicApi(statelessEx3->ServiceScalingPolicies[i]);
                    if (!scalingError.IsSuccess())
                    {
                        return scalingError;
                    }
                    scalingPolicies_.push_back(std::move(scalingDescription));
                }
            }
        }

        break;

    } // case stateless

    case FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL:
    {
        if (updateDescription.Value == nullptr) { return ErrorCodeValue::ArgumentNull; }

        auto * stateful = reinterpret_cast<FABRIC_STATEFUL_SERVICE_UPDATE_DESCRIPTION*>(updateDescription.Value);

        auto flags = stateful->Flags;

        auto validFlags = FABRIC_STATEFUL_SERVICE_TARGET_REPLICA_SET_SIZE | 
                          FABRIC_STATEFUL_SERVICE_MIN_REPLICA_SET_SIZE |
                          FABRIC_STATEFUL_SERVICE_REPLICA_RESTART_WAIT_DURATION | 
                          FABRIC_STATEFUL_SERVICE_QUORUM_LOSS_WAIT_DURATION |
                          FABRIC_STATEFUL_SERVICE_STANDBY_REPLICA_KEEP_DURATION |
                          FABRIC_STATEFUL_SERVICE_PLACEMENT_CONSTRAINTS |
                          FABRIC_STATEFUL_SERVICE_POLICY_LIST |
                          FABRIC_STATEFUL_SERVICE_CORRELATIONS |
                          FABRIC_STATEFUL_SERVICE_METRICS |
                          FABRIC_STATEFUL_SERVICE_MOVE_COST |
                          FABRIC_STATEFUL_SERVICE_SCALING_POLICY;

        if ((flags & ~validFlags) != 0) 
        { 
            return TraceAndGetInvalidArgumentError(wformatString(GET_NS_RC( Invalid_Flags ), flags));
        }

        serviceKind_ = FABRIC_SERVICE_KIND::FABRIC_SERVICE_KIND_STATEFUL;

        if ((flags & FABRIC_STATEFUL_SERVICE_TARGET_REPLICA_SET_SIZE) != 0)
        {
            updateFlags_ |= Flags::TargetReplicaSetSize;
            targetReplicaSetSize_ = stateful->TargetReplicaSetSize;
        }

        if ((flags & FABRIC_STATEFUL_SERVICE_REPLICA_RESTART_WAIT_DURATION) != 0)
        {
            updateFlags_ |= Flags::ReplicaRestartWaitDuration;
            replicaRestartWaitDuration_ = TimeSpan::FromSeconds(stateful->ReplicaRestartWaitDurationSeconds);
        }

        if ((flags & FABRIC_STATEFUL_SERVICE_QUORUM_LOSS_WAIT_DURATION) != 0)
        {
            updateFlags_ |= Flags::QuorumLossWaitDuration;
            quorumLossWaitDuration_ = TimeSpan::FromSeconds(stateful->QuorumLossWaitDurationSeconds);
        }

        if (stateful->Reserved == nullptr) { break; }

        auto * statefulEx1 = reinterpret_cast<FABRIC_STATEFUL_SERVICE_UPDATE_DESCRIPTION_EX1*>(stateful->Reserved);

        if ((flags & FABRIC_STATEFUL_SERVICE_STANDBY_REPLICA_KEEP_DURATION) != 0)
        {
            updateFlags_ |= Flags::StandByReplicaKeepDuration;
            standByReplicaKeepDuration_ = TimeSpan::FromSeconds(statefulEx1->StandByReplicaKeepDurationSeconds);
        }

        if (statefulEx1->Reserved == nullptr) { break; }

        auto * statefulEx2 = reinterpret_cast<FABRIC_STATEFUL_SERVICE_UPDATE_DESCRIPTION_EX2*>(statefulEx1->Reserved);

        if ((flags & FABRIC_STATEFUL_SERVICE_MIN_REPLICA_SET_SIZE) != 0)
        {
            updateFlags_ |= Flags::MinReplicaSetSize;
            minReplicaSetSize_ = statefulEx2->MinReplicaSetSize;
        }

        if (statefulEx2->Reserved == nullptr) { break; }

        auto * statefulEx3 = reinterpret_cast<FABRIC_STATEFUL_SERVICE_UPDATE_DESCRIPTION_EX3*>(statefulEx2->Reserved);

        if ((flags & FABRIC_STATEFUL_SERVICE_PLACEMENT_CONSTRAINTS) != 0)
        {
            updateFlags_ |= Flags::PlacementConstraints;
            auto hr = StringUtility::LpcwstrToWstring(statefulEx3->PlacementConstraints, true /*acceptNull*/, placementConstraints_);
            if (hr < 0) { return ErrorCode::FromHResult(hr); }
        }

        if ((flags & FABRIC_STATEFUL_SERVICE_CORRELATIONS) != 0)
        {
            updateFlags_ |= Flags::Correlations;
            for (std::uint32_t i = 0; i < statefulEx3->CorrelationCount; i++)
            {
                std::wstring correlationServiceName;
                auto hr = StringUtility::LpcwstrToWstring(statefulEx3->Correlations[i].ServiceName, true /*acceptNull*/, correlationServiceName);
                if (hr < 0) { return ErrorCode::FromHResult(hr); }

                Reliability::ServiceCorrelationDescription correlationDescription(correlationServiceName, statefulEx3->Correlations[i].Scheme);

                serviceCorrelations_.push_back(correlationDescription);
            }
        }

        if ((flags & FABRIC_STATEFUL_SERVICE_METRICS) != 0)
        {
            updateFlags_ |= Flags::Metrics;
            for (std::uint32_t i = 0; i < statefulEx3->MetricCount; i++)
            {
                std::wstring metricsName;
                auto hr = StringUtility::LpcwstrToWstring(statefulEx3->Metrics[i].Name, true /*acceptNull*/, metricsName);
                if (hr < 0) { return ErrorCode::FromHResult(hr); }
                metrics_.push_back(Reliability::ServiceLoadMetricDescription(
                    std::move(metricsName),
                    statefulEx3->Metrics[i].Weight,
                    statefulEx3->Metrics[i].PrimaryDefaultLoad,
                    statefulEx3->Metrics[i].SecondaryDefaultLoad));
            }
        }

        if ((flags & FABRIC_STATEFUL_SERVICE_POLICY_LIST) != 0)
        {
            updateFlags_ |= Flags::PlacementPolicyList;
            auto pList = reinterpret_cast<FABRIC_SERVICE_PLACEMENT_POLICY_LIST*>(statefulEx3->PolicyList);

            for (std::uint32_t i = 0; i < pList->PolicyCount; i++)
            {
                std::wstring domainName;
                FABRIC_SERVICE_PLACEMENT_POLICY_DESCRIPTION & policyDesc = pList->Policies[i];
                ServicePlacementPolicyHelper::PolicyDescriptionToDomainName(policyDesc, domainName);
                placementPolicies_.push_back(ServiceModel::ServicePlacementPolicyDescription(std::move(domainName), policyDesc.Type));
            }

        }

        if (statefulEx3->Reserved == nullptr) { break; }

        auto * statefulEx4 = reinterpret_cast<FABRIC_STATEFUL_SERVICE_UPDATE_DESCRIPTION_EX4*>(statefulEx3->Reserved);

        if ((flags & FABRIC_STATEFUL_SERVICE_MOVE_COST) != 0)
        {
            updateFlags_ |= Flags::DefaultMoveCost;
            defaultMoveCost_ = statefulEx4->DefaultMoveCost;
        }

        if (statefulEx4->Reserved == nullptr) { break; }

        auto * statefulEx5 = reinterpret_cast<FABRIC_STATEFUL_SERVICE_UPDATE_DESCRIPTION_EX5*>(statefulEx4->Reserved);

        auto error = this->FromRepartitionDescription(statefulEx5->RepartitionKind, statefulEx5->RepartitionDescription);
        if (!error.IsSuccess()) { return error; }

        if ((flags & FABRIC_STATEFUL_SERVICE_SCALING_POLICY) != 0)
        {
            updateFlags_ |= Flags::ScalingPolicy;

            if (statefulEx5->ScalingPolicyCount > 1)
            {
                // Currently, only one scaling policy is allowed per service.
                // Vector is there for future uses (when services could have multiple scaling policies).
                return ErrorCode(ErrorCodeValue::InvalidServiceScalingPolicy, wformatString(GET_NS_RC(ScalingPolicy_Scaling_Count), statefulEx5->ScalingPolicyCount));
            }
            if (statefulEx5->ScalingPolicyCount > 0)
            {
                for (std::uint32_t i = 0; i < statefulEx5->ScalingPolicyCount; i++)
                {
                    Reliability::ServiceScalingPolicyDescription scalingDescription;
                    auto scalingError = scalingDescription.FromPublicApi(statefulEx5->ServiceScalingPolicies[i]);
                    if (!scalingError.IsSuccess())
                    {
                        return scalingError;
                    }
                    scalingPolicies_.push_back(std::move(scalingDescription));
                }
            }
        }

        break;

    } // case stateful

    default:
        return TraceAndGetInvalidArgumentError(wformatString("{0} {1}", GET_NS_RC( Invalid_Service_Kind ), static_cast<int>(updateDescription.Kind)));
    };

    return ErrorCodeValue::Success;
}

ErrorCode ServiceUpdateDescription::FromRepartitionDescription(
    FABRIC_SERVICE_PARTITION_KIND const publicKind,
    void * publicDescription)
{
    if (publicDescription == nullptr || publicKind == FABRIC_SERVICE_PARTITION_KIND_INVALID)
    {
        return ErrorCodeValue::Success;
    }

    auto kind = PartitionKind::FromPublicApi(publicKind);
    if (kind != PartitionKind::Named)
    {
        return TraceAndGetInvalidArgumentError(wformatString(GET_NS_RC(Update_Unsupported_Scheme), (kind == PartitionKind::Invalid) 
            ? static_cast<int>(publicKind) 
            : kind));
    }

    auto * casted = reinterpret_cast<FABRIC_NAMED_REPARTITION_DESCRIPTION*>(publicDescription);

    std::vector<std::wstring> toAdd;
    auto hr = StringUtility::FromLPCWSTRArray(casted->NamesToAddCount, casted->NamesToAdd, toAdd);
    if (hr < 0) { return ErrorCode::FromHResult(hr); }

    std::vector<std::wstring> toRemove;
    hr = StringUtility::FromLPCWSTRArray(casted->NamesToRemoveCount, casted->NamesToRemove, toRemove);
    if (hr < 0) { return ErrorCode::FromHResult(hr); }

    repartitionDescription_ = std::make_shared<NamedRepartitionDescription>(std::move(toAdd), std::move(toRemove));

    return ErrorCodeValue::Success;
}

ErrorCode ServiceUpdateDescription::IsValid() const
{
    if (updateFlags_ & ~Flags::ValidServiceUpdateFlags)
    {
        return TraceAndGetInvalidArgumentError(wformatString(GET_NS_RC( Invalid_Flags ), updateFlags_));
    }

    return ErrorCode::Success();
}

ErrorCode ServiceUpdateDescription::TryUpdateServiceDescription(
    /* [in][out] */ PartitionedServiceDescriptor & psd,
    /* [out] */ bool & isUpdated,
    /* [out] */ std::vector<Reliability::ConsistencyUnitDescription> & addedCuids,
    /* [out] */ std::vector<Reliability::ConsistencyUnitDescription> & removedCuids) const
{
    auto & serviceDescription = psd.MutableService;

    auto error = this->TryUpdateServiceDescription(
        serviceDescription,
        true, // allowRepartition
        isUpdated);

    if (!error.IsSuccess()) { return error; }

    if (Repartition)
    {
        switch (Repartition->get_Kind())
        {
        case PartitionKind::Named:
        {
            auto * casted = dynamic_cast<NamedRepartitionDescription*>(Repartition.get());

            error = psd.AddNamedPartitions(casted->NamesToAdd, addedCuids);
            if (!error.IsSuccess()) { return error; }

            error = psd.RemoveNamedPartitions(casted->NamesToRemove, removedCuids);
            if (!error.IsSuccess()) { return error; }

            if (!isUpdated)
            {
                isUpdated = true;

                serviceDescription.put_UpdateVersion(serviceDescription.get_UpdateVersion() + 1);
            }

            break;
        }
        default:
            return TraceAndGetInvalidArgumentError(wformatString(GET_NS_RC(Update_Unsupported_Scheme), Repartition->get_Kind()));
        }
    }

    return ErrorCodeValue::Success;
}

ErrorCode ServiceUpdateDescription::TryUpdateServiceDescription(
    /* [in][out] */ ServiceDescription & serviceDescription,
    /* [out] */ bool & isUpdated) const
{
    return this->TryUpdateServiceDescription(
        serviceDescription,
        false, // allowRepartition
        isUpdated);
}

ErrorCode ServiceUpdateDescription::TryUpdateServiceDescription(
    /* [in][out] */ ServiceDescription & serviceDescription,
    bool allowRepartition,
    /* [out] */ bool & isUpdated) const
{
    isUpdated = false;

    if ((serviceKind_ == FABRIC_SERVICE_KIND::FABRIC_SERVICE_KIND_STATELESS && serviceDescription.get_IsStateful()) ||
        (serviceKind_ == FABRIC_SERVICE_KIND::FABRIC_SERVICE_KIND_STATEFUL && !serviceDescription.get_IsStateful()))
    {
        return TraceAndGetInvalidArgumentError(wformatString("{0} {1}", GET_NS_RC(Invalid_Service_Kind), serviceKind_));
    }

    if (UpdateTargetReplicaSetSize)
    {
        int minReplicaSetSize = (UpdateMinReplicaSetSize ? minReplicaSetSize_ : serviceDescription.get_MinReplicaSetSize());

        if (targetReplicaSetSize_ < 1 && (targetReplicaSetSize_ != -1 || serviceDescription.get_IsStateful()))
        {
            return TraceAndGetInvalidArgumentError(wformatString("{0} {1}", GET_NS_RC(Invalid_Target_Replicas), targetReplicaSetSize_));
        }
        else if (serviceDescription.get_IsStateful() && minReplicaSetSize > targetReplicaSetSize_)
        {
            return TraceAndGetInvalidArgumentError(wformatString("{0} ({1}, {2})", GET_NS_RC(Invalid_Minimum_Target), minReplicaSetSize, targetReplicaSetSize_));
        }

        serviceDescription.put_TargetReplicaSetSize(targetReplicaSetSize_);
        isUpdated = true;
    }

    if (UpdateMinReplicaSetSize)
    {
        if (minReplicaSetSize_ < 1 || minReplicaSetSize_ > serviceDescription.get_TargetReplicaSetSize())
        {
            return TraceAndGetInvalidArgumentError(wformatString("{0} ({1}, {2})", GET_NS_RC(Invalid_Minimum_Target), minReplicaSetSize_, serviceDescription.get_TargetReplicaSetSize()));
        }

        serviceDescription.put_MinReplicaSetSize(minReplicaSetSize_);
        isUpdated = true;
    }

    if (UpdateReplicaRestartWaitDuration)
    {
        serviceDescription.put_ReplicaRestartWaitDuration(ReplicaRestartWaitDuration);
        isUpdated = true;
    }

    if (UpdateQuorumLossWaitDuration)
    {
        serviceDescription.put_QuorumLossWaitDuration(QuorumLossWaitDuration);
        isUpdated = true;
    }

    if (UpdateStandByReplicaKeepDuration)
    {
        serviceDescription.put_StandByReplicaKeepDuration(StandByReplicaKeepDuration);
        isUpdated = true;
    }

    if (UpdatePlacementConstraints)
    {
        serviceDescription.put_PlacementConstraints(std::wstring(PlacementConstraints));
        isUpdated = true;
    }

    if (UpdateMetrics)
    {
        serviceDescription.put_Metrics(std::vector<Reliability::ServiceLoadMetricDescription>(metrics_));
        isUpdated = true;
    }

    if (UpdatePlacementPolicies)
    {
        serviceDescription.put_PlacementPolicies(std::vector<ServiceModel::ServicePlacementPolicyDescription>(placementPolicies_));
        isUpdated = true;
    }

    if (UpdateCorrelations)
    {
        serviceDescription.put_Correlations(std::vector<Reliability::ServiceCorrelationDescription>(serviceCorrelations_));
        isUpdated = true;
    }

    if (UpdateDefaultMoveCost)
    {
        serviceDescription.put_DefaultMoveCost(defaultMoveCost_);
        isUpdated = true;
    }

    if (Repartition && !allowRepartition)
    {
        return TraceAndGetInvalidArgumentError(wformatString(GET_NS_RC(Update_Unsupported_Repartition)));
    }

    if (InitializationData)
    {
        serviceDescription.put_InitializationData(std::vector<std::byte>(*InitializationData));
        isUpdated = true;
    }

    if (UpdateScalingPolicy)
    {
        serviceDescription.put_ScalingPolicies(scalingPolicies_);
        isUpdated = true;
    }

    if (isUpdated)
    {
        serviceDescription.put_UpdateVersion(serviceDescription.get_UpdateVersion() + 1);
    }

    return ErrorCode::Success();
}

ErrorCode ServiceUpdateDescription::TryDiffForUpgrade(
    /* [in] */ Naming::PartitionedServiceDescriptor & targetPsd,
    /* [in] */ Naming::PartitionedServiceDescriptor & activePsd,
    /* [out] */ std::shared_ptr<ServiceUpdateDescription> & updateDescriptionResult,
    /* [out] */ std::shared_ptr<ServiceUpdateDescription> & rollbackUpdateDescriptionResult)
{
    auto updateDescription = std::make_shared<ServiceUpdateDescription>();
    auto rollbackUpdateDescription = std::make_shared<ServiceUpdateDescription>();

    auto const & target = targetPsd.Service;
    auto const & active = activePsd.Service;

    if (targetPsd.Service.get_IsStateful())
    {
        if (active.get_MinReplicaSetSize() != target.get_MinReplicaSetSize())
        {
            updateDescription->UpdateMinReplicaSetSize = true;
            updateDescription->MinReplicaSetSize = target.get_MinReplicaSetSize();
            rollbackUpdateDescription->UpdateMinReplicaSetSize = true;
            rollbackUpdateDescription->MinReplicaSetSize = active.get_MinReplicaSetSize();
        }

        if (active.get_ReplicaRestartWaitDuration() != target.get_ReplicaRestartWaitDuration())
        {
            updateDescription->UpdateReplicaRestartWaitDuration = true;
            updateDescription->ReplicaRestartWaitDuration = target.get_ReplicaRestartWaitDuration();
            rollbackUpdateDescription->UpdateReplicaRestartWaitDuration = true;
            rollbackUpdateDescription->ReplicaRestartWaitDuration = active.get_ReplicaRestartWaitDuration();
        }

        if (active.get_QuorumLossWaitDuration() != target.get_QuorumLossWaitDuration())
        {
            updateDescription->UpdateQuorumLossWaitDuration = true;
            updateDescription->QuorumLossWaitDuration = target.get_QuorumLossWaitDuration();
            rollbackUpdateDescription->UpdateQuorumLossWaitDuration = true;
            rollbackUpdateDescription->QuorumLossWaitDuration = active.get_QuorumLossWaitDuration();
        }

        if (active.get_StandByReplicaKeepDuration() != target.get_StandByReplicaKeepDuration())
        {
            updateDescription->UpdateStandByReplicaKeepDuration = true;
            updateDescription->StandByReplicaKeepDuration = target.get_StandByReplicaKeepDuration();
            rollbackUpdateDescription->UpdateStandByReplicaKeepDuration = true;
            rollbackUpdateDescription->StandByReplicaKeepDuration = active.get_StandByReplicaKeepDuration();
        }
    }

    // Corresponds to min size in stateless
    if (active.get_TargetReplicaSetSize() != target.get_TargetReplicaSetSize())
    {
        updateDescription->UpdateTargetReplicaSetSize = true;
        updateDescription->TargetReplicaSetSize = target.get_TargetReplicaSetSize();
        rollbackUpdateDescription->UpdateTargetReplicaSetSize = true;
        rollbackUpdateDescription->TargetReplicaSetSize = active.get_TargetReplicaSetSize();
    }

    if (active.get_Correlations() != target.get_Correlations())
    {
        updateDescription->UpdateCorrelations = true;
        updateDescription->Correlations = target.get_Correlations();
        rollbackUpdateDescription->UpdateCorrelations = true;
        rollbackUpdateDescription->Correlations = active.get_Correlations();
    }

    if (active.get_PlacementConstraints() != target.get_PlacementConstraints())
    {
        updateDescription->UpdatePlacementConstraints = true;
        updateDescription->PlacementConstraints = target.get_PlacementConstraints();
        rollbackUpdateDescription->UpdatePlacementConstraints = true;
        rollbackUpdateDescription->PlacementConstraints = active.get_PlacementConstraints();
    }

    if (active.get_Metrics() != target.get_Metrics())
    {
        updateDescription->UpdateMetrics = true;
        updateDescription->Metrics = target.get_Metrics();
        rollbackUpdateDescription->UpdateMetrics = true;
        rollbackUpdateDescription->Metrics = active.get_Metrics();
    }

    if (active.get_PlacementPolicies() != target.get_PlacementPolicies())
    {
        updateDescription->UpdatePlacementPolicies = true;
        updateDescription->PlacementPolicies = target.get_PlacementPolicies();
        rollbackUpdateDescription->UpdatePlacementPolicies = true;
        rollbackUpdateDescription->PlacementPolicies = active.get_PlacementPolicies();
    }

    if (active.get_DefaultMoveCost() != target.get_DefaultMoveCost())
    {
        updateDescription->UpdateDefaultMoveCost = true;
        updateDescription->DefaultMoveCost = static_cast<FABRIC_MOVE_COST>(target.get_DefaultMoveCost());
        rollbackUpdateDescription->UpdateDefaultMoveCost = true;
        rollbackUpdateDescription->DefaultMoveCost = static_cast<FABRIC_MOVE_COST>(active.get_DefaultMoveCost());
    }

    if (activePsd.PartitionScheme == FABRIC_PARTITION_SCHEME_NAMED)
    {
        if (targetPsd.Names.empty())
        {
            return ErrorCode(
                ErrorCodeValue::ApplicationUpgradeValidationError, 
                wformatString(GET_NS_RC( Invalid_Partition_Names ), targetPsd.Service.get_Name()));
        }

        targetPsd.SortNamesForUpgradeDiff();
        activePsd.SortNamesForUpgradeDiff();

        std::size_t tx = 0;
        std::size_t ax = 0;

        std::vector<std::wstring> addedNames;
        std::vector<std::wstring> removedNames;

        while (tx<targetPsd.Names.size() && ax<activePsd.Names.size())
        {
            if (targetPsd.Names[tx] == activePsd.Names[ax])
            {
                ++tx;
                ++ax;
            }
            else if (targetPsd.Names[tx] < activePsd.Names[ax])
            {
                addedNames.push_back(targetPsd.Names[tx++]);
            }
            else
            {
                removedNames.push_back(activePsd.Names[ax++]);
            }
        }

        while (tx<targetPsd.Names.size())
        {
            addedNames.push_back(targetPsd.Names[tx++]);
        }

        while (ax<activePsd.Names.size())
        {
            removedNames.push_back(activePsd.Names[ax++]);
        }

        // FM currently does not support adding and removing partitions 
        // in the same update operation.
        //
        if (!addedNames.empty() && !removedNames.empty())
        {
            return ErrorCode(
                ErrorCodeValue::ApplicationUpgradeValidationError, 
                wformatString(GET_NS_RC( Update_Unsupported_AddRemove ), activePsd.Service.get_Name()));
        }

        updateDescription->Repartition = std::make_shared<NamedRepartitionDescription>(addedNames, removedNames);
        rollbackUpdateDescription->Repartition = std::make_shared<NamedRepartitionDescription>(removedNames, addedNames);
    }

    bool shouldUpdateInitData = (active.get_InitializationData().size() !=  target.get_InitializationData().size());

    if (!shouldUpdateInitData)
    {
        for (auto ix=0; ix<active.get_InitializationData().size(); ++ix)
        {
            if (active.get_InitializationData()[ix] != target.get_InitializationData()[ix])
            {
                shouldUpdateInitData = true;
                break;
            }
        }
    }

    if (shouldUpdateInitData)
    {
        updateDescription->InitializationData = std::make_shared<std::vector<std::byte>>(target.get_InitializationData());
        rollbackUpdateDescription->InitializationData = std::make_shared<std::vector<std::byte>>(active.get_InitializationData());
    }

    if (active.get_ScalingPolicies() != target.get_ScalingPolicies())
    {
        updateDescription->UpdateScalingPolicy = true;
        updateDescription->ScalingPolicies = target.get_ScalingPolicies();
        rollbackUpdateDescription->UpdateScalingPolicy = true;
        rollbackUpdateDescription->ScalingPolicies = active.get_ScalingPolicies();
    }

    if (updateDescription->UpdateFlags != 0 || updateDescription->Repartition.get() != nullptr)
    {
        updateDescriptionResult = std::move(updateDescription);
        rollbackUpdateDescriptionResult = std::move(rollbackUpdateDescription);
    }

    return ErrorCodeValue::Success;
}

void ServiceUpdateDescription::WriteToEtw(std::uint16_t contextSequenceId) const
{
    ServiceModel::ServiceModelEventSource::Trace->ServiceUpdateDescription(
        contextSequenceId,
        static_cast<int>(updateFlags_),
        targetReplicaSetSize_,
        minReplicaSetSize_,
        replicaRestartWaitDuration_,
        quorumLossWaitDuration_,
        standByReplicaKeepDuration_,
        serviceCorrelations_,
        placementConstraints_,
        metrics_,
        placementPolicies_,
        static_cast<int>(defaultMoveCost_),
        repartitionDescription_.get() == nullptr ? RepartitionDescription() : *repartitionDescription_,
        initializationData_.get() == nullptr ? -1 : static_cast<int>(initializationData_->size()));
}

void ServiceUpdateDescription::WriteTo(/* [in] */ Common::TextWriter& w, Common::FormatOptions const&) const
{
    w << "flags=" << updateFlags_;
    w << ", target=" << targetReplicaSetSize_;
    w << ", min=" << minReplicaSetSize_;
    w << ", restart=" << replicaRestartWaitDuration_;
    w << ", ql=" << quorumLossWaitDuration_;
    w << ", standby=" << standByReplicaKeepDuration_;
    w << ", correlations=" << serviceCorrelations_;
    w << ", placements=" << placementConstraints_;
    w << ", metrics=" << metrics_;
    w << ", policies=" << placementPolicies_;
    w << ", movecost=" << defaultMoveCost_;

    if (repartitionDescription_) 
    { 
        w << ", repartition=[" << *repartitionDescription_ << "]"; 
    }
    else
    {
        w << ", repartition=null";
    }

    w << ", scalingPolicies=" << scalingPolicies_;
    
    if (initializationData_)
    {
        w << ", initData=" << initializationData_->size() << "bytes";
    }
    else
    {
        w << ", initData=null";
    }
}

ErrorCode ServiceUpdateDescription::TraceAndGetInvalidArgumentError(std::wstring && msg) const
{
    Trace.WriteWarning(TraceComponent, "{0}", msg);

    return ErrorCode(ErrorCodeValue::InvalidArgument, std::move(msg));
}
