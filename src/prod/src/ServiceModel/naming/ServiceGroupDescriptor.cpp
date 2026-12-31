// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"
#include "Common/Utility.h"
#include "ServiceModel/PublicApiList.h"

import std;
import opensf.common.error;
import opensf.common.serialization;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.naming;

namespace Naming
{
    using namespace Common;

    StringLiteral const FabricClientTraceType("FabricClient");

    ServiceGroupDescriptor::ServiceGroupDescriptor()
        : serviceGroupDescription_()
        , serviceDescriptor_()
    {
    }

    ErrorCode ServiceGroupDescriptor::Create(/* [in] */ PartitionedServiceDescriptor const & serviceDescription, /* [out] */ ServiceGroupDescriptor & result)
    {
        // unpack the CServiceGroupDescription store in the intialization data of the serviceDescription
        std::vector<byte> initData(serviceDescription.Service.InitializationData);
        ErrorCode error = FabricSerializer::Deserialize(result.serviceGroupDescription_, initData);

        if (error.IsSuccess())
        {
            // replace the services InitializationData with the actual initialization data of the service group
            PartitionedServiceDescriptor svcGrpServiceDescriptor(serviceDescription, std::move(result.serviceGroupDescription_.ServiceGroupInitializationData));
            result.serviceDescriptor_ = std::move(svcGrpServiceDescriptor);
        }

        return error;
    }
        
    void ServiceGroupDescriptor::ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_SERVICE_GROUP_DESCRIPTION & serviceGroupDescription) const
    {
        // service description for service group
        auto serviceDescription = heap.AddItem<FABRIC_SERVICE_DESCRIPTION>();
        serviceDescriptor_.ToPublicApi(heap, *serviceDescription);

        serviceGroupDescription.Description = serviceDescription.GetRawPointer();

        // service member descriptions
        auto const & memberData = serviceGroupDescription_.ServiceGroupMemberData;
        auto const memberCount = ServiceModel::CheckedPublicApiCount(memberData.size());
        auto members = heap.AddArray<FABRIC_SERVICE_GROUP_MEMBER_DESCRIPTION>(memberCount);

        for (std::size_t i = 0; i < memberCount; ++i)
        {
            auto const & member = memberData[i];
            members[i].ServiceName = heap.AddString(member.ServiceName);
            members[i].ServiceType = heap.AddString(member.ServiceType);

            auto const & data = member.ServiceGroupMemberInitializationData;
            members[i].InitializationDataSize = ServiceModel::CheckedPublicApiCount(data.size());
            if (!data.empty())
            {
                auto initData = heap.AddArray<byte>(members[i].InitializationDataSize).GetRawArray();
                members[i].InitializationData = initData;

                copy_n_checked(
                    begin(data),
                    members[i].InitializationDataSize,
                    initData,
                    members[i].InitializationDataSize);
            }
            else
            {
                members[i].InitializationData = nullptr;
            }

            members[i].MetricCount = ServiceModel::CheckedPublicApiCount(member.Metrics.size());
            if (!member.Metrics.empty())
            {
                members[i].Metrics = heap.AddArray<FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION>(members[i].MetricCount).GetRawArray();

                for (std::size_t j = 0; j < members[i].MetricCount; ++j)
                {
                    members[i].Metrics[j].Name = heap.AddString(member.Metrics[j].Name);
                    members[i].Metrics[j].Weight = member.Metrics[j].Weight;
                    members[i].Metrics[j].PrimaryDefaultLoad = member.Metrics[j].PrimaryDefaultLoad;
                    members[i].Metrics[j].SecondaryDefaultLoad = member.Metrics[j].SecondaryDefaultLoad;
                }
            }
            else
            {
                members[i].Metrics = nullptr;
            }
        }

        serviceGroupDescription.MemberDescriptions = members.GetRawArray();
        serviceGroupDescription.MemberCount = memberCount;
    }

    ErrorCode ServiceGroupDescriptor::GetServiceDescriptorForMember(/* [in] */ NamingUri const & name, /* [out] */ PartitionedServiceDescriptor & memberServiceDescription)
    {
        for (auto it = begin(serviceGroupDescription_.ServiceGroupMemberData); it != end(serviceGroupDescription_.ServiceGroupMemberData); ++it)
        {
            NamingUri memberName;
            if (!NamingUri::TryParse(it->ServiceName, memberName))
            {
                Trace.WriteWarning(FabricClientTraceType, "Could not parse ServiceName '{0}'", it->ServiceName);
                return ErrorCode(ErrorCodeValue::InvalidNameUri);
            }

            if (name == memberName)
            {
                // construct the member service description by replacing 
                //      ServiceName
                //      ServiceType
                //      InitializationData
                //      Metrics
                // in the ServiceGroup service description

                ServiceModel::ServiceTypeIdentifier type;
                ErrorCode error = ServiceModel::ServiceTypeIdentifier::FromString(it->ServiceType, type);
                if (!error.IsSuccess()) 
                {
                    Trace.WriteWarning(FabricClientTraceType, "Could not parse ServiceType '{0}'", it->ServiceType);
                    return error;
                }

                std::wstring serviceName = it->ServiceName;
                std::vector<byte> initData = it->ServiceGroupMemberInitializationData;

                std::vector<Reliability::ServiceLoadMetricDescription> loadMetrics;

                for (auto metricIt = begin(it->Metrics); metricIt != end(it->Metrics); ++metricIt)
                {
                    Reliability::ServiceLoadMetricDescription metric(
                        metricIt->Name, 
                        metricIt->Weight, 
                        metricIt->PrimaryDefaultLoad,
                        metricIt->SecondaryDefaultLoad);

                    loadMetrics.push_back(std::move(metric));
                }

                memberServiceDescription = PartitionedServiceDescriptor(
                    serviceDescriptor_, 
                    std::move(serviceName), 
                    std::move(type), 
                    std::move(initData), 
                    std::move(loadMetrics), 
                    0);

                return ErrorCode::Success();
            }
        }

        Trace.WriteWarning(FabricClientTraceType, "Could not find service group member description for '{0}'", name);
        return ErrorCode(ErrorCodeValue::NameNotFound);
    }
}
