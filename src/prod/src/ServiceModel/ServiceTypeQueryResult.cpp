// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.strings;
import opensf.fabrictypes;
import opensf.servicemodel.queryresults;

using namespace std;
using namespace Common;
using namespace ServiceModel;

ServiceTypeQueryResult::ServiceTypeQueryResult() 
    : serviceTypeDescription_()
    , serviceManifestVersion_()
    , isServiceGroup_(false)
{
}

ServiceTypeQueryResult::ServiceTypeQueryResult(
    ServiceTypeDescription const & serviceTypeDescription, 
    wstring const & serviceManifestVersion,
    wstring const & serviceManifestName)
    : serviceTypeDescription_(serviceTypeDescription)
    , serviceManifestVersion_(serviceManifestVersion)
    , serviceManifestName_(serviceManifestName)
    , isServiceGroup_(false)
{
}

void ServiceTypeQueryResult::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_SERVICE_TYPE_QUERY_RESULT_ITEM & publicServiceTypeQueryResult) const
{
    publicServiceTypeQueryResult.ServiceManifestVersion = heap.AddString(serviceManifestVersion_);

    auto publicServiceTypeDescription = heap.AddItem<FABRIC_SERVICE_TYPE_DESCRIPTION>();
    serviceTypeDescription_.ToPublicApi(heap,*publicServiceTypeDescription);
    publicServiceTypeQueryResult.ServiceTypeDescription = publicServiceTypeDescription.GetRawPointer();

    auto publicServiceTypeQueryResultEx1 = heap.AddItem<FABRIC_SERVICE_TYPE_QUERY_RESULT_ITEM_EX1>();
    publicServiceTypeQueryResult.Reserved = publicServiceTypeQueryResultEx1.GetRawPointer();

    publicServiceTypeQueryResultEx1->ServiceManifestName = heap.AddString(serviceManifestName_);

    auto publicServiceTypeQueryResultEx2 = heap.AddItem<FABRIC_SERVICE_TYPE_QUERY_RESULT_ITEM_EX2>();
    publicServiceTypeQueryResultEx1->Reserved = publicServiceTypeQueryResultEx2.GetRawPointer();
    publicServiceTypeQueryResultEx2->IsServiceGroup = isServiceGroup_;
}

ErrorCode ServiceTypeQueryResult::FromPublicApi(/* [in] */ FABRIC_SERVICE_TYPE_QUERY_RESULT_ITEM const& publicServiceTypeQueryResult)
{
    auto hr = StringUtility::LpcwstrToWstring(
        publicServiceTypeQueryResult.ServiceManifestVersion,
        false /*acceptNull*/, 
        ParameterValidator::MinStringSize,
        ParameterValidator::MaxFilePathSize,
        serviceManifestVersion_);
    if (hr < 0) { return ErrorCode::FromHResult(hr); }

    if (publicServiceTypeQueryResult.Reserved != nullptr)
    {
        auto publicServiceTypeQueryResultEx = reinterpret_cast<FABRIC_SERVICE_TYPE_QUERY_RESULT_ITEM_EX1 *>(publicServiceTypeQueryResult.Reserved);

        hr = StringUtility::LpcwstrToWstring(
            publicServiceTypeQueryResultEx->ServiceManifestName,
            false /*acceptNull*/, 
            ParameterValidator::MinStringSize,
            ParameterValidator::MaxFilePathSize,
            serviceManifestName_);
        if (hr < 0) { return ErrorCode::FromHResult(hr); }

        if (publicServiceTypeQueryResultEx->Reserved != nullptr)
        {
            auto publicServiceTypeQueryResultEx2 = reinterpret_cast<FABRIC_SERVICE_TYPE_QUERY_RESULT_ITEM_EX2 *>(publicServiceTypeQueryResultEx->Reserved);

            isServiceGroup_ = publicServiceTypeQueryResultEx2->IsServiceGroup ? true : false;
        }
    }

    auto publicServiceTypeDescription = reinterpret_cast<FABRIC_SERVICE_TYPE_DESCRIPTION *>(publicServiceTypeQueryResult.ServiceTypeDescription);
    
    return serviceTypeDescription_.FromPublicApi(*publicServiceTypeDescription);
}

void ServiceTypeQueryResult::WriteTo(TextWriter& w, FormatOptions const &) const
{
    w.Write(ToString());
}

wstring ServiceTypeQueryResult::ToString() const
{
   return wformatString(
       "ServiceTypeDescription = '{0}'; ServiceManifestVersion = '{1}'; ServiceManifestName = '{2}", 
       serviceTypeDescription_.ToString(), 
       serviceManifestVersion_,
       serviceManifestName_);    
}
