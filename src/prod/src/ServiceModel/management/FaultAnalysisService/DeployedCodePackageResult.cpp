// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.faultanalysis;

using namespace Common;

using namespace Management::FaultAnalysisService;

StringLiteral const TraceComponent("DeployedCodePackageResult");

DeployedCodePackageResult::DeployedCodePackageResult()
: nodeName_(L"")
, applicationName_()
, serviceManifestName_(L"")
, servicePackageActivationId_(L"")
, codePackageName_(L"")
, codePackageInstanceId_()
{
}

DeployedCodePackageResult::DeployedCodePackageResult(DeployedCodePackageResult && other)
: nodeName_(std::move(other.nodeName_))
, applicationName_(std::move(other.applicationName_))
, serviceManifestName_(std::move(other.serviceManifestName_))
, servicePackageActivationId_(std::move(other.servicePackageActivationId_))
, codePackageName_(std::move(other.codePackageName_))
, codePackageInstanceId_(std::move(other.codePackageInstanceId_))
{
}

ErrorCode DeployedCodePackageResult::FromPublicApi(FABRIC_DEPLOYED_CODE_PACKAGE_RESULT const & publicResult)
{
    auto hr = StringUtility::LpcwstrToWstring(publicResult.NodeName, true, nodeName_);
    if (hr < 0)
    {
        Trace.WriteWarning(TraceComponent, "DeployedCodePackageResult::FromPublicApi/Failed to parse NodeName");
        return ErrorCode::FromHResult(hr);
    }

    hr = NamingUri::TryParse(publicResult.ApplicationName, L"TraceId", applicationName_);
    if (hr < 0)
    {
        Trace.WriteWarning(TraceComponent, "DeployedCodePackageResult::FromPublicApi/Failed to parse ApplicationName");
        return ErrorCodeValue::InvalidNameUri;
    }

    hr = StringUtility::LpcwstrToWstring(publicResult.ServiceManifestName, true, serviceManifestName_);
    if (hr < 0)
    {
        Trace.WriteWarning(TraceComponent, "DeployedCodePackageResult::FromPublicApi/Failed to parse ServiceManifestName");
        return ErrorCode::FromHResult(hr);
    }

    hr = StringUtility::LpcwstrToWstring(publicResult.CodePackageName, true, codePackageName_);
    if (hr < 0)
    {
        Trace.WriteWarning(TraceComponent, "DeployedCodePackageResult::FromPublicApi/Failed to parse CodePackageName");
        return ErrorCode::FromHResult(hr);
    }

    if (publicResult.Reserved != nullptr)
    {
        auto ex1 = (FABRIC_DEPLOYED_CODE_PACKAGE_RESULT_EX1*)publicResult.Reserved;

        hr = StringUtility::LpcwstrToWstring(ex1->ServicePackageActivationId, true, servicePackageActivationId_);
        if (hr < 0)
        {
            Trace.WriteWarning(TraceComponent, "DeployedCodePackageResult::FromPublicApi/Failed to parse ServicePackageActivationId.");
            return ErrorCode::FromHResult(hr);
        }
    }

    codePackageInstanceId_ = publicResult.CodePackageInstanceId;

    return ErrorCodeValue::Success;
}

void DeployedCodePackageResult::ToPublicApi(/* [in] */ ScopedHeap & heap, /* [out] */ FABRIC_DEPLOYED_CODE_PACKAGE_RESULT & publicResult) const
{
    publicResult.NodeName = heap.AddString(nodeName_);

    publicResult.ApplicationName = heap.AddString(applicationName_.Name);

    publicResult.ServiceManifestName = heap.AddString(serviceManifestName_);

    publicResult.CodePackageName = heap.AddString(codePackageName_);

    publicResult.CodePackageInstanceId = codePackageInstanceId_;

    auto ex1 = heap.AddItem<FABRIC_DEPLOYED_CODE_PACKAGE_RESULT_EX1>();
    ex1->ServicePackageActivationId = heap.AddString(servicePackageActivationId_);
    ex1->Reserved = nullptr;

    publicResult.Reserved = ex1.GetRawPointer();
}

