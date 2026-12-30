// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/SizeEstimationMacros.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.common.serialization;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace std;
using namespace Common;
using namespace ServiceModel;

StringLiteral const TraceSource("ServiceEntity");

INITIALIZE_SIZE_ESTIMATION(ServiceEntityHealthInformation)

ServiceEntityHealthInformation::ServiceEntityHealthInformation()
    : EntityHealthInformation(FABRIC_HEALTH_REPORT_KIND_SERVICE)
    , serviceName_()
    , instanceId_(opensf::invalid_instance_id)
{
}

ServiceEntityHealthInformation::ServiceEntityHealthInformation(
    std::wstring const & serviceName,
    FABRIC_INSTANCE_ID instanceId)
    : EntityHealthInformation(FABRIC_HEALTH_REPORT_KIND_SERVICE)
    , serviceName_(serviceName)
    , instanceId_(instanceId)
{
}

ErrorCode ServiceEntityHealthInformation::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [in] */ FABRIC_HEALTH_INFORMATION * commonHealthInformation,
    /* [out] */ FABRIC_HEALTH_REPORT & healthReport) const
{
    auto serviceHealthReport = heap.AddItem<FABRIC_SERVICE_HEALTH_REPORT>();

    serviceHealthReport->ServiceName = heap.AddString(serviceName_);
    serviceHealthReport->HealthInformation = commonHealthInformation;

    healthReport.Kind = kind_;
    healthReport.Value = serviceHealthReport.GetRawPointer();
    return ErrorCode::Success();
}

ErrorCode ServiceEntityHealthInformation::FromPublicApi(
    FABRIC_HEALTH_REPORT const & healthReport,
    /* [in][out] */ HealthInformation & commonHealthInformation,
    /* [out] */ AttributeList & attributes)
{
    (void)attributes;

    kind_ = healthReport.Kind;

    auto serviceHealthReport = reinterpret_cast<FABRIC_SERVICE_HEALTH_REPORT *>(healthReport.Value);

    auto hr = StringUtility::LpcwstrToWstring(serviceHealthReport->ServiceName, false, ParameterValidator::MinStringSize, ParameterValidator::MaxStringSize, serviceName_);
    if (hr < 0)
    {
        return ErrorCode::FromHResult(hr);
    }

    instanceId_ = opensf::invalid_instance_id;
    return commonHealthInformation.FromCommonPublicApi(*serviceHealthReport->HealthInformation);
}
