// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.tracing;
import opensf.clustermanager.rollout;

using namespace Common;
using namespace Naming;
using namespace Management::ClusterManager;
using namespace ServiceModel;

StoreDataApplicationManifest::StoreDataApplicationManifest()
    : typeName_()
    , typeVersion_()
    , applicationManifest_()
    , healthPolicy_()
    , applicationParameters_()
{
}

StoreDataApplicationManifest::StoreDataApplicationManifest(
    ServiceModelTypeName const & typeName,
    ServiceModelVersion const & typeVersion)
    : typeName_(typeName)
    , typeVersion_(typeVersion)
    , applicationManifest_()
    , healthPolicy_()
    , applicationParameters_()
{
}

StoreDataApplicationManifest::StoreDataApplicationManifest(
    StoreDataApplicationManifest && other)
    : typeName_(std::move(other.typeName_))
    , typeVersion_(std::move(other.typeVersion_))
    , applicationManifest_(std::move(other.applicationManifest_))
    , healthPolicy_(std::move(other.healthPolicy_))
    , applicationParameters_(std::move(other.applicationParameters_))
{
}

StoreDataApplicationManifest::StoreDataApplicationManifest(
    ServiceModelTypeName const & typeName,
    ServiceModelVersion const & typeVersion,
    std::wstring && applicationManifest,
    ServiceModel::ApplicationHealthPolicy && healthPolicy,
    std::map<std::wstring, std::wstring> && applicationParameters)
    : typeName_(typeName)
    , typeVersion_(typeVersion)    
    , applicationManifest_(std::move(applicationManifest))
    , healthPolicy_(std::move(healthPolicy))
    , applicationParameters_(std::move(applicationParameters))
{
}

std::wstring const & StoreDataApplicationManifest::get_Type() const
{
    return Constants::StoreType_ApplicationManifest;
}

std::wstring StoreDataApplicationManifest::ConstructKey() const
{
    std::wstring temp;
    StringWriter writer(temp);
    writer.Write("{0}{1}{2}",
        typeName_,
        Constants::TokenDelimeter,
        typeVersion_);
    return temp;
}

void StoreDataApplicationManifest::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    std::wstring applicationParameters = L"";
    for (auto itApplicationParameter = applicationParameters_.begin(); itApplicationParameter != applicationParameters_.end(); ++ itApplicationParameter)
    {
        applicationParameters.append(wformatString("{0}={1};", itApplicationParameter->first, itApplicationParameter->second));
    }

    w.Write("StoreDataApplicationManifest[{0}, {1}, {2}]", typeName_, typeVersion_, applicationParameters);
}

std::map<std::wstring, std::wstring> StoreDataApplicationManifest::GetMergedApplicationParameters(
    std::map<std::wstring, std::wstring> const & parameters) const
{
    auto mergedParameters = parameters;

    for (auto it=applicationParameters_.begin(); it!=applicationParameters_.end(); ++it)
    {
        auto find_it = mergedParameters.find(it->first);
        if (find_it == mergedParameters.end())
        {
            mergedParameters.insert(*it);
        }
    }

    return std::move(mergedParameters);
}
