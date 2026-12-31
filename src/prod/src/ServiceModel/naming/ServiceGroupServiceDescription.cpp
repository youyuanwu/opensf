// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/Throw.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.error;
import opensf.common.serialization;
import opensf.common.strings;
import opensf.fabrictypes;
import opensf.servicemodel.naming;

namespace Naming
{ 
    using namespace Common;

    ServiceGroupServiceDescription::ServiceGroupServiceDescription()
    {
    }

    Common::SfResult ServiceGroupServiceDescription::FromServiceGroupDescription(FABRIC_SERVICE_GROUP_DESCRIPTION const & description)
    {
        if (description.Description == nullptr)
        {
            return Common::HResultValues::ArgumentNull;
        }

        serviceDescription_ = heap_.AddItem<FABRIC_SERVICE_DESCRIPTION>();

        // create the description for the service group service
        auto hr = ProcessServiceDescription(description);
        if (hr < 0) { return hr; }

        // process the members and extract loadmetrics and move cost
        hr = ProcessMembers(description);
        if (hr < 0) { return hr; }

        // set the serialized service group description as initialization data on the service description
        hr = UpdateInitializationData();
        if (hr < 0) { return hr; }

        // set the aggregated load metrics
        if (!std::in_range<Common::Win32ULong>(loadMetrics_.size()))
        {
            return ErrorCode::FromWin32Error(Common::detail::ArithmeticOverflowError().value()).ToHResult();
        }
        UpdateLoadMetrics();
        
        return Common::HResultValues::Success;
    }

    Common::SfResult ServiceGroupServiceDescription::ProcessServiceDescription(FABRIC_SERVICE_GROUP_DESCRIPTION const & description)
    {
        std::uint32_t initializationDataSize = 0;
        unsigned char* initializationData = nullptr;

        std::set<NamingUri> serviceInstanceNames;

        *serviceDescription_.GetRawPointer() = *description.Description;

        switch (description.Description->Kind)
        {
        case FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS:
            {
                auto statelessServiceDescription = heap_.AddItem<FABRIC_STATELESS_SERVICE_DESCRIPTION>();

                if (!description.Description->Value) return Common::HResultValues::ArgumentNull;
                *statelessServiceDescription.GetRawPointer() =
                    *static_cast<FABRIC_STATELESS_SERVICE_DESCRIPTION const *>(description.Description->Value);

                initializationData = statelessServiceDescription->InitializationData;
                initializationDataSize = statelessServiceDescription->InitializationDataSize;

                if (nullptr == statelessServiceDescription->ServiceTypeName ||
                    nullptr == statelessServiceDescription->ServiceName)
                {
                    return Common::HResultValues::ArgumentNull;
                }

                if (!NamingUri::TryParse(statelessServiceDescription->ServiceName, "ServiceName", nameServiceGroupUri_).IsSuccess() ||
                    !nameServiceGroupUri_.Fragment.empty())
                {
                    return Common::HResultValues::InvalidArgument;
                }

                serviceGroupDescription_.HasPersistedState = false;

                serviceDescription_->Value = statelessServiceDescription.GetRawPointer();
            }
            break;

        case FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL:
            {
                auto statefulServiceDescription = heap_.AddItem<FABRIC_STATEFUL_SERVICE_DESCRIPTION>();

                if (!description.Description->Value) return Common::HResultValues::ArgumentNull;
                *statefulServiceDescription.GetRawPointer() =
                    *static_cast<FABRIC_STATEFUL_SERVICE_DESCRIPTION const *>(description.Description->Value);

                initializationData = statefulServiceDescription->InitializationData;
                initializationDataSize = statefulServiceDescription->InitializationDataSize;

                if (nullptr == statefulServiceDescription->ServiceTypeName ||
                    nullptr == statefulServiceDescription->ServiceName)
                {

                    return Common::HResultValues::ArgumentNull;
                }

                if (!NamingUri::TryParse(statefulServiceDescription->ServiceName, "ServiceName", nameServiceGroupUri_).IsSuccess() ||
                    !nameServiceGroupUri_.Fragment.empty())
                {

                    return Common::HResultValues::InvalidArgument;
                }

                serviceGroupDescription_.HasPersistedState = statefulServiceDescription->HasPersistedState;

                serviceDescription_->Value = statefulServiceDescription.GetRawPointer();
            }
            break;

        default: 
            return Common::HResultValues::InvalidArgument;
        }

        if ((0 == initializationDataSize && nullptr != initializationData) ||
            (0 != initializationDataSize && nullptr == initializationData))
        {

            return Common::HResultValues::InvalidArgument;
        }

        if (0 != initializationDataSize)
        {
            serviceGroupDescription_.ServiceGroupInitializationData.insert_range(
                serviceGroupDescription_.ServiceGroupInitializationData.begin(),
                std::as_bytes(std::span(initializationData, initializationDataSize)));
        }

        return Common::HResultValues::Success;
    }

    Common::SfResult ServiceGroupServiceDescription::ProcessMembers(FABRIC_SERVICE_GROUP_DESCRIPTION const & description)
    {
        if ((0 == description.MemberCount && nullptr != description.MemberDescriptions) ||
            (0 != description.MemberCount && nullptr == description.MemberDescriptions) ||
            (0 == description.MemberCount))
        {
            return Common::HResultValues::InvalidArgument;
        }

        serviceGroupDescription_.ServiceGroupMemberData.resize(description.MemberCount);

        for (std::size_t index = 0; index < serviceGroupDescription_.ServiceGroupMemberData.size(); index++)
        {
            auto hr = ProcessMemberDescription(description.MemberDescriptions[index], index);
            if (hr < 0) { return hr; }
        }

        return Common::HResultValues::Success;
    }

    Common::SfResult ServiceGroupServiceDescription::ProcessMemberDescription(FABRIC_SERVICE_GROUP_MEMBER_DESCRIPTION const & memberDescription, std::size_t memberIndex)
    {
        NamingUri memberName;

        //
        // Check input.
        //
        if ((0 == memberDescription.InitializationDataSize && nullptr != memberDescription.InitializationData) ||
            (0 != memberDescription.InitializationDataSize && nullptr == memberDescription.InitializationData))
        {
            return Common::HResultValues::InvalidArgument;
        }

        if ((0 == memberDescription.MetricCount && nullptr != memberDescription.Metrics) ||
            (0 != memberDescription.MetricCount && nullptr == memberDescription.Metrics))
        {
            return Common::HResultValues::InvalidArgument;
        }

        if (nullptr == memberDescription.ServiceType || nullptr == memberDescription.ServiceName)
        {
            return Common::HResultValues::ArgumentNull;
        }

        if (!NamingUri::TryParse(memberDescription.ServiceName, "ServiceName", memberName).IsSuccess())
        {
            return Common::HResultValues::InvalidArgument;
        }

        if (!StringUtility::AreEqualCaseInsensitive(memberName.Authority, nameServiceGroupUri_.Authority) ||
            !StringUtility::AreEqualCaseInsensitive(memberName.Path, nameServiceGroupUri_.Path) ||
            memberName.Fragment.empty())
        {
            return Common::HResultValues::InvalidArgument;
        }

        if (serviceInstanceNames_.end() != serviceInstanceNames_.find(memberName))
        {
            return Common::HResultValues::InvalidArgument;
        }

        serviceInstanceNames_.insert(memberName);

        //
        // Populate each service group member from caller's input.
        //
        serviceGroupDescription_.ServiceGroupMemberData[memberIndex].Identifier = Common::Guid::NewGuid().AsGUID();
        serviceGroupDescription_.ServiceGroupMemberData[memberIndex].ServiceDescriptionType = serviceDescription_->Kind;
        serviceGroupDescription_.ServiceGroupMemberData[memberIndex].ServiceType = memberDescription.ServiceType; 
        serviceGroupDescription_.ServiceGroupMemberData[memberIndex].ServiceName = memberName.Name; 
        
        if (0 != memberDescription.InitializationDataSize)
        {
            serviceGroupDescription_.ServiceGroupMemberData[memberIndex].ServiceGroupMemberInitializationData.insert_range(
                serviceGroupDescription_.ServiceGroupMemberData[memberIndex].ServiceGroupMemberInitializationData.begin(),
                std::as_bytes(std::span(memberDescription.InitializationData, memberDescription.InitializationDataSize)));
        }

        auto hr = Common::HResultValues::Success;
        //
        // Add LoadMetrics
        //
        for (std::uint32_t metricIndex = 0; metricIndex < memberDescription.MetricCount; ++metricIndex)
        {
            // aggregate in group description
            hr = AddLoadMetric(memberDescription.Metrics[metricIndex]);
            if (hr < 0) { return hr; }

            // add to member description
            ServiceModel::CServiceGroupMemberLoadMetricDescription metricDescription;
            
            hr = StringUtility::LpcwstrToWstring(memberDescription.Metrics[metricIndex].Name, true /*acceptNull*/, metricDescription.Name);
            if (hr < 0) { return hr; }
                
            metricDescription.Weight = memberDescription.Metrics[metricIndex].Weight;
            metricDescription.PrimaryDefaultLoad = memberDescription.Metrics[metricIndex].PrimaryDefaultLoad;
            metricDescription.SecondaryDefaultLoad = memberDescription.Metrics[metricIndex].SecondaryDefaultLoad;

            serviceGroupDescription_.ServiceGroupMemberData[memberIndex].Metrics.push_back(metricDescription);
        }

        return Common::HResultValues::Success;
    }

    Common::SfResult ServiceGroupServiceDescription::AddLoadMetric(/* [in] */ FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION const & loadMetric)
    {
        std::wstring name;
        auto hr = StringUtility::LpcwstrToWstring(loadMetric.Name, false /*acceptNull*/, name);
        if (hr < 0) { return hr; }

        if (name.empty())
        {
            return Common::HResultValues::InvalidArgument;
        }

        auto it = loadMetrics_.find(name);
        if (it == std::end(loadMetrics_))
        {
            loadMetrics_[name].PrimaryDefaultLoad = loadMetric.PrimaryDefaultLoad;
            loadMetrics_[name].SecondaryDefaultLoad = loadMetric.SecondaryDefaultLoad;
            loadMetrics_[name].Weight = loadMetric.Weight;
            loadMetrics_[name].Name = nullptr; // populated in UpdateLoadMetrics (no need to copy the string twice)
        }
        else
        {
            if (it->second.PrimaryDefaultLoad > ~loadMetric.PrimaryDefaultLoad)
            {
                // aggregated default load would overflow
                return Common::HResultValues::InvalidArgument;
            }

            if (it->second.SecondaryDefaultLoad > ~loadMetric.SecondaryDefaultLoad)
            {
                // aggregated default load would overflow
                return Common::HResultValues::InvalidArgument;
            }

            it->second.PrimaryDefaultLoad += loadMetric.PrimaryDefaultLoad;
            it->second.SecondaryDefaultLoad += loadMetric.SecondaryDefaultLoad;
            it->second.Weight = std::max(it->second.Weight, loadMetric.Weight);
        }

        return Common::HResultValues::Success;
    }

    Common::SfResult ServiceGroupServiceDescription::UpdateInitializationData()
    {
        FabricSerializer::Serialize(&serviceGroupDescription_, serializedServiceGroupDescription_);
        if (!std::in_range<std::uint32_t>(serializedServiceGroupDescription_.size()))
        {
            return ErrorCode::FromWin32Error(Common::detail::ArithmeticOverflowError().value()).ToHResult();
        }
        auto newInitializationDataSize = static_cast<std::uint32_t>(serializedServiceGroupDescription_.size());

        switch (serviceDescription_->Kind)
        {
        case FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS:
            {
                FABRIC_STATELESS_SERVICE_DESCRIPTION * statelessServiceDescription = (FABRIC_STATELESS_SERVICE_DESCRIPTION*)serviceDescription_->Value;
                statelessServiceDescription->InitializationDataSize = newInitializationDataSize;
                statelessServiceDescription->InitializationData = reinterpret_cast<unsigned char *>(serializedServiceGroupDescription_.data());
            }
            break;

        case FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL:
            {
                FABRIC_STATEFUL_SERVICE_DESCRIPTION * statefulServiceDescription = (FABRIC_STATEFUL_SERVICE_DESCRIPTION*)serviceDescription_->Value;
                statefulServiceDescription->InitializationDataSize = newInitializationDataSize;
                statefulServiceDescription->InitializationData = reinterpret_cast<unsigned char *>(serializedServiceGroupDescription_.data());
            }
            break;
        }

        return Common::HResultValues::Success;
    }

    void ServiceGroupServiceDescription::UpdateLoadMetrics()
    {
        if (loadMetrics_.empty())
        {
            return;
        }

        auto const count = static_cast<Common::Win32ULong>(loadMetrics_.size());
        auto metrics = heap_.AddArray<FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION>(count);

        std::size_t index = 0;
        for (auto it = std::begin(loadMetrics_); it != std::end(loadMetrics_); ++it, ++index)
        {
            metrics[index].PrimaryDefaultLoad = it->second.PrimaryDefaultLoad;
            metrics[index].SecondaryDefaultLoad = it->second.SecondaryDefaultLoad;
            metrics[index].Weight = it->second.Weight;

            metrics[index].Name = heap_.AddString(it->first);
        }

        switch (serviceDescription_->Kind)
        {
        case FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS:
            {
                FABRIC_STATELESS_SERVICE_DESCRIPTION * statelessServiceDescription = (FABRIC_STATELESS_SERVICE_DESCRIPTION*)serviceDescription_->Value;
                if (statelessServiceDescription->MetricCount == 0)
                {
                    statelessServiceDescription->MetricCount = count;
                    statelessServiceDescription->Metrics = metrics.GetRawArray();
                }
            }
            break;

        case FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL:
            {
                FABRIC_STATEFUL_SERVICE_DESCRIPTION * statefulServiceDescription = (FABRIC_STATEFUL_SERVICE_DESCRIPTION*)serviceDescription_->Value;
                if (statefulServiceDescription->MetricCount == 0)
                {
                    statefulServiceDescription->MetricCount = count;
                    statefulServiceDescription->Metrics = metrics.GetRawArray();
                }
            }
            break;
        }
    }

    FABRIC_SERVICE_DESCRIPTION * ServiceGroupServiceDescription::GetRawPointer()
    {
        return serviceDescription_.GetRawPointer();
    }
} 
