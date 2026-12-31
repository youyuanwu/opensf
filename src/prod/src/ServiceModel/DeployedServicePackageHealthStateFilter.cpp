// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"
#include "Common/StringResource.h"
#include "Common/macro.h"
#include "inc/resourceids.h"

import std;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

StringLiteral const TraceSource("DeployedServicePackageHealthStateFilter");

DeployedServicePackageHealthStateFilter::DeployedServicePackageHealthStateFilter()
    : Common::IFabricJsonSerializable()
    , Serialization::FabricSerializable()
    , healthStateFilter_(0)
    , serviceManifestNameFilter_()
    , servicePackageActivationIdFilterSPtr_()
{
}

DeployedServicePackageHealthStateFilter::DeployedServicePackageHealthStateFilter(
    HealthStateFilterMask healthStateFilter)
    : Common::IFabricJsonSerializable()
    , Serialization::FabricSerializable()
    , healthStateFilter_(healthStateFilter)
    , serviceManifestNameFilter_()
    , servicePackageActivationIdFilterSPtr_()
{
}

DeployedServicePackageHealthStateFilter::~DeployedServicePackageHealthStateFilter()
{
}

std::wstring DeployedServicePackageHealthStateFilter::ToJsonString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<DeployedServicePackageHealthStateFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
         return std::wstring();
    }

    return objectString;
}

ErrorCode DeployedServicePackageHealthStateFilter::FromJsonString(std::wstring const & str, /* [in][out] */ DeployedServicePackageHealthStateFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}

bool DeployedServicePackageHealthStateFilter::IsRespected(FABRIC_HEALTH_STATE healthState) const
{
	bool returnAllOnDefault = !(this->IsDefaultFilter());
    
	return HealthStateFilterHelper::StateRespectsFilter(healthStateFilter_, healthState, returnAllOnDefault);
}

bool DeployedServicePackageHealthStateFilter::IsDefaultFilter() const
{
	return (serviceManifestNameFilter_.empty() && servicePackageActivationIdFilterSPtr_ == nullptr);
}

ErrorCode DeployedServicePackageHealthStateFilter::FromPublicApi(FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATE_FILTER const & publicDeployedServicePackageHealthStateFilter)
{
    healthStateFilter_ = publicDeployedServicePackageHealthStateFilter.HealthStateFilter;

    // ServiceManifestNameFilter
    {
        auto hr = StringUtility::LpcwstrToWstring(publicDeployedServicePackageHealthStateFilter.ServiceManifestNameFilter, true, 0, ParameterValidator::MaxStringSize, serviceManifestNameFilter_);
        if (hr < 0)
        {
            auto error = ErrorCode::FromHResult(hr, wformatString("{0} {1}, {2}, {3}.", GET_COMMON_RC(Invalid_LPCWSTR_Length), L"ServiceManifestNameFilter", 0, ParameterValidator::MaxStringSize));
            Trace.WriteInfo(TraceSource, "ServiceManifestNameFilter::FromPublicApi error: {0}", error);
            return error;
        }
    }

    if (publicDeployedServicePackageHealthStateFilter.Reserved == nullptr)
    {
        return ErrorCode::Success();
    }

    auto ex1 = (FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATE_FILTER_EX1*)publicDeployedServicePackageHealthStateFilter.Reserved;

    // ServicePackageActivationIdFilter
    {
		if (ex1->ServicePackageActivationIdFilter != nullptr)
		{
			std::wstring servicePackageActivationIdFilter;
			auto error = StringUtility::LpcwstrToWstring2(ex1->ServicePackageActivationIdFilter, true, servicePackageActivationIdFilter);
			if (!error.IsSuccess())
			{
				Trace.WriteInfo(TraceSource, "ServicePackageActivationIdFilter::FromPublicApi error: {0}", error);
				return error;
			}

			servicePackageActivationIdFilterSPtr_ = std::make_shared<std::wstring>(std::move(servicePackageActivationIdFilter));
		}
    }

    return ErrorCode::Success();
}

Common::ErrorCode DeployedServicePackageHealthStateFilter::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATE_FILTER & publicFilter) const
{
    publicFilter.HealthStateFilter = healthStateFilter_;
    publicFilter.ServiceManifestNameFilter = heap.AddString(serviceManifestNameFilter_);

	if (servicePackageActivationIdFilterSPtr_ != nullptr)
	{
		auto ex1 = heap.AddItem<FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATE_FILTER_EX1>();
		ex1->ServicePackageActivationIdFilter = heap.AddString(*servicePackageActivationIdFilterSPtr_);
		publicFilter.Reserved = ex1.GetRawPointer();
	}
    
    return ErrorCode::Success();
}
