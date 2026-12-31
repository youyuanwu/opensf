// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/SizeEstimationMacros.h"
#include "ServiceModel/PublicApplicationParameters.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.serialization;
import opensf.common.strings;
import opensf.fabrictypes.internal;
import opensf.servicemodel.queryresults;
import opensf.servicemodel.upgrades;

using namespace std;
using namespace Common;
using namespace ServiceModel;

INITIALIZE_SIZE_ESTIMATION(ApplicationQueryResult)

ApplicationQueryResult::ApplicationQueryResult()
    : applicationName_()
    , applicationTypeName_()
    , applicationTypeVersion_()
    , applicationStatus_(ApplicationStatus::Invalid)
    , healthState_(FABRIC_HEALTH_STATE_UNKNOWN)
    , applicationParameters_()
    , applicationDefinitionKind_(FABRIC_APPLICATION_DEFINITION_KIND_INVALID)
    , upgradeTypeVersion_()
    , upgradeParameters_()
{
}

ApplicationQueryResult::ApplicationQueryResult(
    Common::Uri const & applicationName, 
    std::wstring const & applicationTypeName, 
    std::wstring const & applicationTypeVersion,
    ApplicationStatus::Enum applicationStatus,
    std::map<std::wstring, std::wstring> const & applicationParameters,
    FABRIC_APPLICATION_DEFINITION_KIND const applicationDefinitionKind,
    std::wstring const & upgradeTypeVersion, 
    std::map<std::wstring, std::wstring> const & upgradeParameters)
    : applicationName_(applicationName)
    , applicationTypeName_(applicationTypeName)
    , applicationTypeVersion_(applicationTypeVersion)
    , applicationStatus_(applicationStatus)
    , applicationParameters_(applicationParameters)
    , applicationDefinitionKind_(applicationDefinitionKind)
    , healthState_(FABRIC_HEALTH_STATE_UNKNOWN)
    , upgradeTypeVersion_(upgradeTypeVersion)
    , upgradeParameters_(upgradeParameters)
{
}

void ApplicationQueryResult::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_APPLICATION_QUERY_RESULT_ITEM & publicApplicationQueryResult) const
{
    publicApplicationQueryResult.ApplicationName = heap.AddString(applicationName_.ToString());
    publicApplicationQueryResult.ApplicationTypeName = heap.AddString(applicationTypeName_);
    publicApplicationQueryResult.ApplicationTypeVersion = heap.AddString(applicationTypeVersion_);
    publicApplicationQueryResult.Status = ApplicationStatus::ConvertToPublicApplicationStatus(applicationStatus_);
    publicApplicationQueryResult.ApplicationParameters = ToPublicApplicationParameters(heap, applicationParameters_);
    publicApplicationQueryResult.HealthState = healthState_;

    // Ex1 is a deprecated struct
    auto queryResultEx1 = heap.AddItem<FABRIC_APPLICATION_QUERY_RESULT_ITEM_EX1>();
    if (applicationStatus_ == ApplicationStatus::Upgrading)
    {
        queryResultEx1->UpgradeTypeVersion = heap.AddString(upgradeTypeVersion_);

        queryResultEx1->UpgradeParameters = ToPublicApplicationParameters(heap, upgradeParameters_);
    }

    auto queryResultEx2 = heap.AddItem<FABRIC_APPLICATION_QUERY_RESULT_ITEM_EX2>();
    queryResultEx2->ApplicationDefinitionKind = applicationDefinitionKind_;

    queryResultEx1->Reserved = queryResultEx2.GetRawPointer();
    publicApplicationQueryResult.Reserved = queryResultEx1.GetRawPointer();
}

ErrorCode ApplicationQueryResult::FromPublicApi(/* [in] */ FABRIC_APPLICATION_QUERY_RESULT_ITEM const& publicApplicationQueryResult)
{
    if (!Uri::TryParse(publicApplicationQueryResult.ApplicationName, applicationName_))
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument);
    }

    auto hr = StringUtility::LpcwstrToWstring(publicApplicationQueryResult.ApplicationTypeName, false, applicationTypeName_);
    if (hr < 0) { return ErrorCode::FromHResult(hr); }

    hr = StringUtility::LpcwstrToWstring(publicApplicationQueryResult.ApplicationTypeVersion, false, applicationTypeVersion_);
    if (hr < 0) { return ErrorCode::FromHResult(hr); }

    applicationStatus_ = ApplicationStatus::ConvertToServiceModelApplicationStatus(publicApplicationQueryResult.Status);

    auto readParameters = [](FABRIC_APPLICATION_PARAMETER_LIST const * list, bool allowNullValues,
        std::map<std::wstring, std::wstring> & parameters) -> ErrorCode
    {
        if (!list) { return ErrorCode::Success(); }
        if (list->Count && !list->Items) { return ErrorCodeValue::ArgumentNull; }
        for (std::size_t i = 0; i < list->Count; ++i)
        {
            auto const & item = list->Items[i];
            wstring name;
            auto hr = StringUtility::LpcwstrToWstring(item.Name, false, name);
            if (hr < 0) { return ErrorCode::FromHResult(hr); }

            wstring value;
            hr = StringUtility::LpcwstrToWstring(item.Value, allowNullValues, value);
            if (hr < 0) { return ErrorCode::FromHResult(hr); }

            parameters.emplace(std::move(name), std::move(value));
        }
        return ErrorCode::Success();
    };

    auto error = readParameters(publicApplicationQueryResult.ApplicationParameters, false, applicationParameters_);
    if (!error.IsSuccess()) { return error; }

    healthState_ = publicApplicationQueryResult.HealthState;

    if (publicApplicationQueryResult.Reserved != nullptr)
    {
        auto queryResultEx1 = reinterpret_cast<FABRIC_APPLICATION_QUERY_RESULT_ITEM_EX1*>(publicApplicationQueryResult.Reserved);

        if (applicationStatus_ == ApplicationStatus::Upgrading)
        {
            // May have returned empty upgrade values during original query. Allow these on round-trip.
            //
            hr = StringUtility::LpcwstrToWstring(queryResultEx1->UpgradeTypeVersion, true, upgradeTypeVersion_);
            if (hr < 0) { return ErrorCode::FromHResult(hr); }

            error = readParameters(queryResultEx1->UpgradeParameters, true, upgradeParameters_);
            if (!error.IsSuccess()) { return error; }
        }

        if (queryResultEx1->Reserved != nullptr)
        {
            auto queryResultEx2 = reinterpret_cast<FABRIC_APPLICATION_QUERY_RESULT_ITEM_EX2 *>(queryResultEx1->Reserved);
            applicationDefinitionKind_ = queryResultEx2->ApplicationDefinitionKind;
        }
    }

    return ErrorCode::Success();
}

void ApplicationQueryResult::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring ApplicationQueryResult::ToString() const
{
    wstring applicationParameters = L"";
    for (auto itApplicationParameter = applicationParameters_.begin(); itApplicationParameter != applicationParameters_.end(); ++ itApplicationParameter)
    {
        applicationParameters.append(wformatString("{0}={1};", itApplicationParameter->first, itApplicationParameter->second));
    }

    wstring upgradeParameters = L"";
    for (auto it = upgradeParameters_.begin(); it != upgradeParameters_.end(); ++it)
    {
        upgradeParameters.append(wformatString("{0}={1};", it->first, it->second));
    }

    return wformatString("ApplicationName = '{0}', ApplicationTypeName = '{1}', ApplicationTypeVersion = '{2}', ApplicationStatus = '{3}', ApplicationDefinitionKind = '{4}' HealthState = '{5}' ApplicationParameters = '{6}' UpgradeTypeVersion = '{7}' UpgradeParameters = '{8}'",
        applicationName_,
        applicationTypeName_,
        applicationTypeVersion_,
        ApplicationStatus::ToString(applicationStatus_),
        Management::ClusterManager::ApplicationDefinitionKind::Enum(applicationDefinitionKind_),
        healthState_,
        applicationParameters,
        upgradeTypeVersion_,
        upgradeParameters);
}

std::wstring ApplicationQueryResult::CreateContinuationToken() const
{
    return PagingStatus::CreateContinuationToken<Uri>(applicationName_);
}
